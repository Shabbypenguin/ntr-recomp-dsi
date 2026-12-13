#include "interp_census.hpp"

#include <cstdio>
#include <sstream>
#include <streambuf>
#include <string>

namespace {
int failures = 0;
#define CHECK(condition)                                                                                    \
    do {                                                                                                    \
        if (!(condition)) {                                                                                 \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #condition);            \
            ++failures;                                                                                    \
        }                                                                                                   \
    } while (0)

class FailingBuffer final : public std::streambuf {
  protected:
    int_type overflow(int_type) override { return traits_type::eof(); }
};

void test_cpu_totals_and_zero_instruction_calls() {
    ntr::InterpCensus census;
    census.record_execute(ntr::BusCpu::Arm9, 0x01FF8000, 3);
    census.record_execute(ntr::BusCpu::Arm9, 0x01FF8000, 0);
    census.record_execute(ntr::BusCpu::Arm7, 0x02380000, 7);

    std::ostringstream out;
    std::string error;
    CHECK(census.write_summary(out, error));
    const std::string text = out.str();
    CHECK(text.find("cpu=ARM9 execute_calls=2 total_instructions=3 distinct_entry_addresses=1") !=
          std::string::npos);
    CHECK(text.find("cpu=ARM7 execute_calls=1 total_instructions=7 distinct_entry_addresses=1") !=
          std::string::npos);
    CHECK(text.find("entry cpu=ARM9 pc=01ff8000 calls=2 instructions=3") != std::string::npos);
    CHECK(text.find("entry cpu=ARM7 pc=02380000 calls=1 instructions=7") != std::string::npos);
}

void test_top32_fraction_and_tie_order() {
    ntr::InterpCensus census;
    for (uint32_t i = 1; i <= 35; ++i)
        census.record_execute(ntr::BusCpu::Arm7, 0x1000 + i, i);
    census.record_execute(ntr::BusCpu::Arm9, 0x2000, 0);

    std::ostringstream out;
    std::string error;
    CHECK(census.write_summary(out, error));
    const std::string text = out.str();
    CHECK(text.find("cpu=ARM7 execute_calls=35 total_instructions=630 distinct_entry_addresses=35") !=
          std::string::npos);
    CHECK(text.find("top32_instructions=624 top32_fraction=0.990476") != std::string::npos);
    CHECK(text.find("cpu=ARM9 execute_calls=1 total_instructions=0 distinct_entry_addresses=1") !=
          std::string::npos);
    CHECK(text.find("top32_instructions=0 top32_fraction=0.000000") != std::string::npos);

    ntr::InterpCensus tied;
    tied.record_execute(ntr::BusCpu::Arm7, 0x2000, 4);
    tied.record_execute(ntr::BusCpu::Arm7, 0x1000, 4);
    std::ostringstream tied_out;
    CHECK(tied.write_summary(tied_out, error));
    const std::string tied_text = tied_out.str();
    CHECK(tied_text.find("entry cpu=ARM7 pc=00001000 calls=1 instructions=4") <
          tied_text.find("entry cpu=ARM7 pc=00002000 calls=1 instructions=4"));
}

void test_sink_write_failure() {
    ntr::InterpCensus census;
    census.record_execute(ntr::BusCpu::Arm7, 0x02380000, 1);
    FailingBuffer buffer;
    std::ostream out(&buffer);
    std::string error;
    CHECK(!census.write_summary(out, error));
    CHECK(!error.empty());
}
} // namespace

int test_interp_census() {
    test_cpu_totals_and_zero_instruction_calls();
    test_top32_fraction_and_tie_order();
    test_sink_write_failure();
    return failures;
}
