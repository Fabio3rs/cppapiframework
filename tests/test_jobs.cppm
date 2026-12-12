#include <gtest/gtest.h>
#include <memory>
#include <utility>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>
#include <regex>
#include <format>
#include <numeric>
#include <random>
#include <Poco/JSON/Parser.h>
#include <Poco/Exception.h>
#include <Poco/UUIDGenerator.h>
#include <Poco/Redis/Command.h>
#include <pistache/router.h>
#include <cppapiframework/jobs.inc>
#include <cppapiframework/json.inc>
#include <cppapiframework/result.inc>
#include <cppapiframework/logging.inc>
#include <cppapiframework/openapi.inc>
#include <cppapiframework/stdlog.inc>

import cppapiframework;




static constexpr int JSON_INDENT = 5;
static bool jobrunned = false;
static const std::string queue_name = "test_queue_worker:queue:default";
static std::atomic<int64_t> shouldFailAfter{0};

/**
 * @brief First test job
 *
 */
class MockJob : public job::QueueableJob {
    Poco::JSON::Object::Ptr jsondata;
    std::string strdata;
    int integerdata{0};

    std::string jobresult;

  public:
    QUEUEABLE_SERIALIZE(jsondata, strdata, integerdata)

    [[nodiscard]] auto getName() const -> std::string override {
        return getTypeNameByInst(*this);
    }

    void handle() override;

    [[nodiscard]] auto getJobResult() const noexcept -> const std::string & {
        return jobresult;
    }

    MockJob() = default;
    MockJob(const Poco::JSON::Object::Ptr &inputdata, std::string inputstr,
            int inputint);
};

MockJob::MockJob(const Poco::JSON::Object::Ptr &inputdata, std::string inputstr,
                 int inputint)
    : jsondata(inputdata), strdata(std::move(inputstr)), integerdata(inputint) {
}

void MockJob::handle() {
    jobrunned = true;
    jsondata->stringify(std::cout, JSON_INDENT);
    std::cout << std::endl;

    std::stringstream sstr;
    jsondata->stringify(sstr, JSON_INDENT);

    sstr << std::endl;
    sstr << strdata;
    sstr << std::endl;
    sstr << integerdata;

    jobresult = sstr.str();
}

/**
 * @brief Other test job
 *
 */
class OtherPrintJob : public job::QueueableJob {
    Poco::JSON::Object::Ptr data;

  public:
    QUEUEABLE_SERIALIZE(data, shouldfail)

    [[nodiscard]] auto getName() const -> std::string override {
        return getTypeNameByInst(*this);
    }

    bool shouldfail{false};

    void handle() override;

    OtherPrintJob() = default;
    explicit OtherPrintJob(const Poco::JSON::Object::Ptr &inputdata);
};

OtherPrintJob::OtherPrintJob(const Poco::JSON::Object::Ptr &inputdata)
    : data(inputdata) {}

void OtherPrintJob::handle() {
    jobrunned = true;
    if (!data.isNull()) {
        std::cout << PocoJsonStringify::JsonToString(data) << std::endl;
    } else {
        std::cout << "PrintJob data is null" << std::endl;
    }

    if (shouldfail) {
        if (shouldFailAfter != 0) {
            setRetryAfter(shouldFailAfter);
        }

        throw std::runtime_error("Failed by something");
    }
}

/**
 * @brief The tests below
 *
 */

// NOLINTNEXTLINE(hicpp-special-member-functions)
TEST(TestJobHandler, AddJobClassToKnownJobsOk) {
    job::JobsHandler handler;
    EXPECT_FALSE(handler.is_job_registered<MockJob>());

    handler.register_job_handler<MockJob>();

    EXPECT_TRUE(handler.is_job_registered<MockJob>());
}

// NOLINTNEXTLINE(hicpp-special-member-functions)
TEST(TestJobHandler, AddRepeatedJobThrows) {
    job::JobsHandler handler;
    EXPECT_FALSE(handler.is_job_registered<MockJob>());

    handler.register_job_handler<MockJob>();

    EXPECT_TRUE(handler.is_job_registered<MockJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_ANY_THROW(handler.register_job_handler<MockJob>());
}

// NOLINTNEXTLINE
TEST(TestJobHandler, AddDifferentJobNoThrows) {
    job::JobsHandler handler;
    EXPECT_FALSE(handler.is_job_registered<MockJob>());
    EXPECT_FALSE(handler.is_job_registered<OtherPrintJob>());

    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler.register_job_handler<OtherPrintJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler.register_job_handler<MockJob>());

    EXPECT_TRUE(handler.is_job_registered<MockJob>());
    EXPECT_TRUE(handler.is_job_registered<OtherPrintJob>());
}

// NOLINTNEXTLINE
TEST(TestJobHandler, JobPayloadHasItClassName) {
    job::JobsHandler handler;
    EXPECT_FALSE(handler.is_job_registered<MockJob>());
    EXPECT_FALSE(handler.is_job_registered<OtherPrintJob>());

    MockJob mockjob;

    auto payload = job::JobsHandler::create_jobpayload(mockjob);
    const auto className = payload->getValue<std::string>("className");

    EXPECT_EQ(className, job::JobsHandler::getTypeName<MockJob>());
    EXPECT_NE(className, job::JobsHandler::getTypeName<OtherPrintJob>());
}

// NOLINTNEXTLINE
TEST(TestJobHandler, JobPayloadReinstanceCorrectDynCast) {
    job::JobsHandler handler;

    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler.register_job_handler<OtherPrintJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler.register_job_handler<MockJob>());

    Poco::JSON::Object::Ptr payload;

    {
        MockJob mockjob;
        payload = job::JobsHandler::create_jobpayload(mockjob);
    }

    {
        auto jobinstance = handler.instance_from_payload(payload);

        EXPECT_NE(jobinstance, nullptr);
        EXPECT_NE(std::dynamic_pointer_cast<MockJob>(jobinstance), nullptr);
    }
}

// NOLINTNEXTLINE
TEST(TestJobHandler, TestJobDataIntegrity) {
    job::JobsHandler handler;

    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler.register_job_handler<OtherPrintJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler.register_job_handler<MockJob>());

    Poco::JSON::Object::Ptr payload;

    std::string generatedstr;

    {
        Poco::JSON::Object::Ptr tmpjson(new Poco::JSON::Object);
        tmpjson->set("data1", 1);
        tmpjson->set("str", "this is a string");
        tmpjson->set("boolval", true);

        constexpr int ANYTHING_NUM = 123456789;

        MockJob mockjob(tmpjson, "test string asdfghjkl", ANYTHING_NUM);
        payload = job::JobsHandler::create_jobpayload(mockjob);

        EXPECT_TRUE(mockjob.getJobResult().empty());
        mockjob.handle();
        EXPECT_FALSE(mockjob.getJobResult().empty());

        generatedstr = mockjob.getJobResult();
    }

    {
        auto jobinstance = handler.instance_from_payload(payload);

        EXPECT_NE(jobinstance, nullptr);

        auto mockjobptr = std::dynamic_pointer_cast<MockJob>(jobinstance);

        EXPECT_NE(mockjobptr, nullptr);

        EXPECT_TRUE(mockjobptr->getJobResult().empty());
        jobinstance->handle();
        EXPECT_FALSE(mockjobptr->getJobResult().empty());

        EXPECT_EQ(generatedstr, mockjobptr->getJobResult());
    }
}

namespace {
void checkQueueContent(const GenericQueue &queue, const std::string &data) {
    auto queueList = queue.getFullQueue(queue_name);

    auto found = std::find(queueList.begin(), queueList.end(), data);

    for (const auto &val : queueList) {
        std::cout << val << std::endl;
    }

    EXPECT_NE(found, queueList.end());
    EXPECT_GT(queueList.size(), 0);
}
} // namespace

// NOLINTNEXTLINE
TEST(TestJobQueues, NewQueueIsEmptyDoOneIsFalse) {
    std::shared_ptr<job::JobsHandler> handler(
        std::make_shared<job::JobsHandler>());

    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<OtherPrintJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<MockJob>());

    std::shared_ptr<StdQueue> nqueue(std::make_shared<StdQueue>());

    EXPECT_EQ(nqueue->getNumQueues(), 0);

    job::QueueWorker queuew(handler, nqueue);

    EXPECT_FALSE(queuew.do_one(queue_name));
    EXPECT_EQ(nqueue->getQueueSize(queue_name), 0);
}

// NOLINTNEXTLINE
TEST(TestJobQueues, AddToTheQueueProcessRunOne) {
    std::shared_ptr<job::JobsHandler> handler(
        std::make_shared<job::JobsHandler>());

    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<OtherPrintJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<MockJob>());

    std::shared_ptr<StdQueue> nqueue(std::make_shared<StdQueue>());

    EXPECT_EQ(nqueue->getNumQueues(), 0);

    job::QueueWorker queuew(handler, nqueue);

    std::string jobuuid;
    {
        OtherPrintJob anyjob;
        jobuuid = queuew.push(queue_name, anyjob);
        EXPECT_EQ(nqueue->getNumQueues(), 1);
        EXPECT_EQ(nqueue->getQueueSize(queue_name), 1);
    }

    checkQueueContent(*nqueue, "job_instance:" + jobuuid);

    auto nAdded = queuew.getNumberOfPendentJobTypes(queue_name);

    for (const auto &jlist : nAdded) {
        std::cout << jlist.first << "   " << jlist.second << std::endl;
    }

    EXPECT_EQ(job::QueueWorker::getNumberOfJobsByT<OtherPrintJob>(nAdded), 1);

    {
        EXPECT_FALSE(jobrunned);
        EXPECT_TRUE(queuew.do_one(queue_name));
        EXPECT_TRUE(jobrunned);

        EXPECT_EQ(nqueue->getQueueSize(queue_name), 0);
    }
}

// NOLINTNEXTLINE
TEST(TestJobQueues, AddToTheQueueProcessRunOneAndFail) {
    std::shared_ptr<job::JobsHandler> handler(
        std::make_shared<job::JobsHandler>());

    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<OtherPrintJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<MockJob>());

    std::shared_ptr<StdQueue> nqueue(std::make_shared<StdQueue>());

    EXPECT_EQ(nqueue->getNumQueues(), 0);

    job::QueueWorker queuew(handler, nqueue);

    {
        OtherPrintJob anyjob;

        anyjob.shouldfail = true; /// Force fail flag

        queuew.push(queue_name, anyjob);
        EXPECT_EQ(nqueue->getNumQueues(), 1);
        EXPECT_EQ(nqueue->getQueueSize(queue_name), 1);
    }

    {
        EXPECT_FALSE(jobrunned);
        EXPECT_TRUE(queuew.do_one(queue_name));
        EXPECT_TRUE(jobrunned);

        EXPECT_EQ(nqueue->getQueueSize(queue_name), 1); // Job re-added
    }
}

// NOLINTNEXTLINE
TEST(TestJobQueues, AddToTheQueueProcessRunMultipleAllFail) {
    std::shared_ptr<job::JobsHandler> handler(
        std::make_shared<job::JobsHandler>());

    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<OtherPrintJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<MockJob>());

    std::shared_ptr<StdQueue> nqueue(std::make_shared<StdQueue>());

    EXPECT_EQ(nqueue->getNumQueues(), 0);

    job::QueueWorker queuew(handler, nqueue);

    const size_t MAX_TRIES = 3;

    {
        OtherPrintJob anyjob;

        anyjob.shouldfail = true; /// Force fail flag

        anyjob.setMaxTries(MAX_TRIES);

        queuew.push(queue_name, anyjob);
        EXPECT_EQ(nqueue->getNumQueues(), 1);
        EXPECT_EQ(nqueue->getQueueSize(queue_name), 1);
    }

    EXPECT_FALSE(jobrunned);

    for (size_t i = 0; i < MAX_TRIES; i++) {
        EXPECT_TRUE(queuew.do_one(queue_name));
        EXPECT_TRUE(jobrunned);

        EXPECT_EQ(nqueue->getQueueSize(queue_name),
                  i != (MAX_TRIES - 1)); // Job re-added
    }

    EXPECT_EQ(nqueue->getQueueSize(queue_name), 0); // Queue empty
}

// NOLINTNEXTLINE
TEST(TestJobQueues, CheckFailWithRetryAfter) {
    shouldFailAfter = 60;
    auto FuturePos = std::chrono::system_clock::now() +
                     std::chrono::seconds(shouldFailAfter);

    std::shared_ptr<job::JobsHandler> handler(
        std::make_shared<job::JobsHandler>());

    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<OtherPrintJob>());
    // NOLINTNEXTLINE(hicpp-avoid-goto)
    EXPECT_NO_THROW(handler->register_job_handler<MockJob>());

    auto nqueue(std::make_shared<StdQueue>());

    EXPECT_EQ(nqueue->getNumQueues(), 0);

    job::QueueWorker queuew(handler, nqueue);

    std::string uuid;
    {
        OtherPrintJob anyjob;

        anyjob.shouldfail = true;

        anyjob.setMaxTries(3);

        uuid = queuew.push(queue_name, anyjob);
        EXPECT_EQ(nqueue->getNumQueues(), 1);
        EXPECT_EQ(nqueue->getQueueSize(queue_name), 1);
    }

    EXPECT_TRUE(queuew.do_one(queue_name));

    EXPECT_EQ(nqueue->getLaterQueueSize(queue_name), 1);

    auto queueId = nqueue->getLaterQueueTop(queue_name);

    EXPECT_EQ(queueId.data, "job_instance:" + uuid);

    EXPECT_GE(queueId.pos, std::chrono::duration_cast<std::chrono::seconds>(
                               FuturePos.time_since_epoch())
                               .count());
}
