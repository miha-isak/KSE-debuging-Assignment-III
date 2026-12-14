#include "planner.hpp"
#include "report.hpp"

#include <iostream>
#include <sstream>
#include <string_view>
#include <vector>

namespace {

int failures = 0;

void expect(bool condition, std::string_view name) {
    if (!condition) {
        std::cerr << "FAIL: " << name << '\n';
        ++failures;
    }
}

void test_small_job() {
    const std::vector<Job> jobs{{1, 4, 2, true, Priority::normal}};
    const auto plan = make_plan(jobs, 10);
    expect(plan.scheduled.size() == 1, "one job scheduled");
    expect(plan.remaining_sheets == 6, "four sheets used");
    const auto report = summarize(plan, 200'000);
    expect(report.total_sheets == 4, "report sheet total");
    expect(report.total_cost_micros == 800'000, "report cost total");
}

void test_bad_job_and_exact_budget() {
    const std::vector<Job> jobs{
        {11, 0, 1, false, Priority::urgent},
        {12, 2, 1, false, Priority::normal},
    };
    std::ostringstream log;
    const auto plan = make_plan(jobs, 2, {LogLevel::info, &log});
    expect(plan.invalid == std::vector<int>{11}, "zero pages is invalid");
    expect(plan.scheduled.size() == 1, "exact budget fits");
    expect(plan.remaining_sheets == 0, "no sheets left");
    expect(log.str().find("WARN event=invalid_job job_id=11") != std::string::npos,
           "invalid-job diagnostic includes ID");
}
void test_cost_overflow() {
    const std::vector<Job> jobs{
        {21, 100, 30, false, Priority::normal},
    };
    std::ostringstream log;
    const auto plan = make_plan(jobs, 5000);
    expect(plan.invalid == std::vector<int>{}, "no invalid");
    const auto report = summarize(plan, 1'000'000);
    expect(report.total_sheets == 3000, "report sheet total");
    expect(report.total_cost_micros == 3'000'000'000LL, "report cost total");
}
void test_urgent_job() {
    const std::vector<Job> jobs{
        {31, 2, 1, false, Priority::normal},
        {32, 2, 1, false, Priority::urgent},
    };
    const auto plan = make_plan(jobs, 2);
    expect(plan.deferred == std::vector<int>{31}, "deferred normal Priority");
    expect(plan.scheduled.size() == 1, "palned one job");
    expect(plan.remaining_sheets == 0, "no sheets left");
}

void test_max_copyes() {
    const std::vector<Job> jobs{
        {41, 2, 50, false, Priority::normal},
    };
    const auto plan = make_plan(jobs, 100);
    expect(plan.scheduled.size() == 1, "max copyes fits");
    expect(plan.remaining_sheets == 0, "no sheets left");
}
void test_duplex() {
    const std::vector<Job> jobs{
        {51, 3, 10, true, Priority::normal},
    };
    const auto plan = make_plan(jobs, 100);
    expect(plan.scheduled.size() == 1, "max copyes fits");
    const auto report = summarize(plan, 1);
    expect(report.total_sheets == 20, "report sheet total");
}
void test_debug_of_invalid() {
    const std::vector<Job> jobs{
        {61, 1, 51, false, Priority::normal},
    };
    std::ostringstream log;
    const auto plan = make_plan(jobs, 9,{LogLevel::debug,&log});
    expect(plan.scheduled.size() == 0, "no scheduled");
    const auto report = summarize(plan, 1);
    expect(report.total_sheets == 0, "report sheet total");
    expect(log.str().find("DEBUG event=invalid_job job_id=61 job.pages=1; job.copies=51") != std::string::npos,
           "invalid-job debug includes ID, pages, copies");
}

void test_info_of_invalid() {
    const std::vector<Job> jobs{
        {71, 1, 51, false, Priority::normal},
    };
    std::ostringstream log;
    const auto plan = make_plan(jobs, 9,{LogLevel::info,&log});
    expect(plan.scheduled.size() == 0, "no scheduled");
    const auto report = summarize(plan, 1);
    expect(report.total_sheets == 0, "report sheet total");
    expect(log.str().find("DEBUG") == std::string::npos,
           "invalid-job info doesn't includes debug");
}
void test_debug_off() {
    const std::vector<Job> jobs{
        {81, 1, 51, false, Priority::normal},
        {82, 1, 1, false, Priority::normal},
    };
    std::ostringstream log;
    const auto plan = make_plan(jobs, 9,{LogLevel::off,&log});
    const auto report = summarize(plan, 1);
    expect(log.str().empty(),
           "invalid-job info doesn't includes debug");
}

}

int main() {
    test_small_job();
    test_bad_job_and_exact_budget();
    test_cost_overflow();
    test_urgent_job();
    test_max_copyes();
    test_duplex();
    test_debug_off();
    test_debug_of_invalid();
    test_info_of_invalid();
    // Call your regression tests here and use expect() for their assertions.
    if (failures != 0) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "All checks passed\n";
    return 0;
}
