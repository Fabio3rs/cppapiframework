module;

#include <Poco/Base64Encoder.h>
#include <Poco/Crypto/DigestEngine.h>
#include <Poco/Dynamic/Var.h>
#include <Poco/Dynamic/VarHolder.h>
#include <Poco/HMACEngine.h>
#include <Poco/JSON/Array.h>
#include <Poco/JSON/JSON.h>
#include <Poco/JSON/Object.h>
#include <Poco/JSON/ParseHandler.h>
#include <Poco/JSON/Parser.h>
#include <Poco/Net/ConsoleCertificateHandler.h>
#include <Poco/Net/HTMLForm.h>
#include <Poco/Net/HTTPClientSession.h>
#include <Poco/Net/HTTPRequest.h>
#include <Poco/Net/HTTPRequestHandler.h>
#include <Poco/Net/HTTPResponse.h>
#include <Poco/Net/HTTPSClientSession.h>
#include <Poco/Net/KeyConsoleHandler.h>
#include <Poco/Net/MailMessage.h>
#include <Poco/Net/Net.h>
#include <Poco/Net/NetSSL.h>
#include <Poco/Net/SSLManager.h>
#include <Poco/Nullable.h>
#include <Poco/ObjectPool.h>
#include <Poco/Redis/Client.h>
#include <Poco/Redis/Command.h>
#include <Poco/Redis/Redis.h>
#include <Poco/Redis/Type.h>
#include <Poco/SHA1Engine.h>
#include <Poco/StreamCopier.h>
#include <Poco/URI.h>
#include <Poco/UUID.h>
#include <Poco/UUIDGenerator.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <bitset>
#include <cctype>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cppconn/driver.h>
#include <cppconn/exception.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/statement.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <ios>
#include <iostream>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <mysql_connection.h>
#include <mysql_driver.h>
#include <optional>
#include <ostream>
#include <pistache/endpoint.h>
#include <pistache/http.h>
#include <pistache/net.h>
#include <pistache/peer.h>
#include <pistache/router.h>
#include <queue>
#include <random>
#include <ranges>
#include <regex>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unistd.h>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>
#include <version>

export module cppapiframework.jobs;

export import cppapiframework.deps.poco;
import cppapiframework.core;
import cppapiframework.queues;
import cppapiframework.json;

export {
/**
 * @file QueueableJob.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Classe base para os jobs
 * @version 0.1
 * @date 2021-12-23
 *
 * @copyright Copyright (c) 2021
 *
 */

namespace job {
class QueueableJob {
    friend class QueueWorker;

  protected:
    size_t tries{0}, maxtries{3};
    int64_t retryAfter{0};

    bool failed{false};

  public:
    static constexpr std::string_view jobVersionStr

#ifdef CUR_JOB_FRAMEWORK_VERSION
        {CUR_JOB_FRAMEWORK_VERSION};
#else
        {};
#endif

    static auto getJobSystemVersion() -> std::string {
        return std::string(jobVersionStr);
    }

    static auto concatJobSystemVersion(std::string_view str) -> std::string {
        std::string result;
        std::string version = getJobSystemVersion();

        result.reserve(str.size() + version.size() + 1);

        result.append(str);
        result.append(version);
        return result;
    }

    /**
     * @brief get the type name in string format, this is not compile portable,
     * to use in different programs only one compiler should be used
     *
     * @tparam T type
     */
    template <class T>
    static auto getTypeNameByInst(const T & /*ununsed*/) -> std::string {
        return concatJobSystemVersion(typeid(T).name());
    }

    [[nodiscard]] virtual auto dump_json() const -> Poco::JSON::Object::Ptr;

    virtual auto from_json(const Poco::JSON::Object::Ptr &json) -> bool {
        if (json->has("tries")) {
            tries = json->getValue<size_t>("tries");
        }

        if (json->has("maxtries")) {
            maxtries = json->getValue<size_t>("maxtries");
        }

        if (json->has("retryAfter")) {
            retryAfter = json->getValue<int64_t>("retryAfter");
        }

        return true;
    }

    [[nodiscard]] auto getTries() const noexcept { return tries; }
    [[nodiscard]] auto getMaxTries() const noexcept { return maxtries; }
    [[nodiscard]] auto getRetryAfterSecs() const noexcept { return retryAfter; }
    void setMaxTries(size_t n) noexcept { maxtries = n; }

    void setRetryAfter(int64_t seconds) noexcept { retryAfter = seconds; }
    void setRetryAfter(std::chrono::seconds seconds) noexcept {
        retryAfter = seconds.count();
    }

    /**
     * @brief Should retry if error occurred
     *
     * @return true should retry
     * @return false don't retry
     */
    [[nodiscard]] virtual auto retryIfError() const noexcept -> bool {
        return true;
    }

    /**
     * @brief Get the job class name
     *
     * @return std::string_view the string name
     */
    [[nodiscard]] virtual auto getName() const -> std::string = 0;

    /**
     * @brief the job has failed
     *
     * @return true failed
     * @return false not failed
     */
    [[nodiscard]] virtual auto hasFailed() const -> bool { return failed; }

    virtual void handle() = 0;

    QueueableJob(const QueueableJob &) = default;
    auto operator=(const QueueableJob &) -> QueueableJob & = default;

    QueueableJob(QueueableJob &&) = default;
    auto operator=(QueueableJob &&) -> QueueableJob & = default;

    QueueableJob();
    virtual ~QueueableJob();

    template <class T = Poco::JSON::Object::Ptr>
    static void json_obj_get(const Poco::JSON::Object::Ptr &json,
                             const std::string &key,
                             Poco::JSON::Object::Ptr &out) {
        if (json->has(key) && !json->isNull(key)) {
            out = json->getObject(key);
        } else {
            out.reset();
        }
    }

    template <class T = Poco::JSON::Array::Ptr>
    static void json_obj_get(const Poco::JSON::Object::Ptr &json,
                             const std::string &key,
                             Poco::JSON::Array::Ptr &out) {
        if (json->has(key) && !json->isNull(key)) {
            out = json->getArray(key);
        } else {
            out.reset();
        }
    }

    template <class T>
    static void json_obj_get(const Poco::JSON::Object::Ptr &json,
                             const std::string &key, T &out) {
        if (json->has(key) && !json->isNull(key)) {
            out = json->getValue<T>(key);
        } else {
            out = T{};
        }
    }

    template <class T>
    static void json_obj_set(Poco::JSON::Object::Ptr &json,
                             const std::string &key,
                             const Poco::SharedPtr<T> &inval) {
        json->set(key,
                  inval ? Poco::Dynamic::Var(inval) : Poco::Dynamic::Var());
    }

    template <class T>
    static void json_obj_set(Poco::JSON::Object::Ptr &json,
                             const std::string &key,
                             const std::optional<T> &inval) {
        json->set(key, inval ? Poco::Dynamic::Var(inval.value())
                             : Poco::Dynamic::Var());
    }

    template <class T>
    static void json_obj_set(Poco::JSON::Object::Ptr &json,
                             const std::string &key, const T &inval) {
        json->set(key, static_cast<Poco::Dynamic::Var>(inval));
    }
};

} // namespace job



/**
 * @file JobsHandler.hpp
 * @author Fabio Rossini Sluzala ()
 * @brief Cadastro de tipos de jobs, criação de payload em json,
 * instancialização das classes a partir de payloads json
 * @version 0.1
 * @date 2021-12-23
 *
 * @copyright Copyright (c) 2021
 *
 */

namespace job {

enum jobStatus { noerror, errorremove, errorretry, errexcept };

class JobsHandler {
  public:
    using datamap_t = std::unordered_map<std::string, std::string>;

    /**
     * @brief Get the Type Name object. Uses typeid name to get the typename in
     * compile time
     *
     * @tparam T the type
     * @return constexpr std::string_view the name of the type
     */
    template <class T> static auto getTypeName() -> std::string {
        return QueueableJob::concatJobSystemVersion(typeid(T).name());
    }

    template <class T>
    static auto getTypeNameByInst(const T & /*ununsed*/) -> std::string {
        return QueueableJob::concatJobSystemVersion(typeid(T).name());
    }

    /**
     * @brief the function type to instanciate a new job
     *
     */
    using job_instance_fn_t = std::function<std::shared_ptr<QueueableJob>()>;

    /**
     * @brief Adds de job to the handler list
     *
     * @tparam T job class type
     * @throws std::invalid_argument if it's already in the list
     */
    template <class T> void register_job_handler() {
        std::string jobname(getTypeName<T>());
        if (joblist.find(jobname) != joblist.end()) {
            throw std::invalid_argument("Job já cadastrado na lista: " +
                                        jobname);
        }

        joblist[jobname] = []() { return std::make_shared<T>(); };
    }

    /**
     * @brief Test if a job is registered by it's type
     *
     * @tparam T job type
     * @return true handler registered
     * @return false handler not registered
     */
    template <class T> [[nodiscard]] auto is_job_registered() const -> bool {
        return is_job_registered_name(std::string(getTypeName<T>()));
    }

    /**
     * @brief Test if a job is registered by it's string type name
     *
     * @param jobname the type name in string
     * @return true handler registered
     * @return false handler not registered
     */
    [[nodiscard]] auto is_job_registered_name(const std::string &jobname) const
        -> bool {
        return joblist.find(jobname) != joblist.end();
    }

    /**
     * @brief Returns the function that instances a new job
     *
     * @param jobname the job class name
     * @return job_instance_fn_t function
     */
    [[nodiscard]] auto instance_job_fn(const std::string &jobname) const
        -> job_instance_fn_t {
        return joblist.at(jobname);
    }

    /**
     * @brief receives a json payload and instanciates the job class
     *
     * @param payload json payload
     * @return std::shared_ptr<QueueableJob> job class instance ptr
     */
    [[nodiscard]] auto
    // NOLINTNEXTLINE(readability-make-member-function-const)
    instance_from_payload(const Poco::JSON::Object::Ptr &payload)
        -> std::shared_ptr<QueueableJob> {
        job_instance_fn_t jobfn =
            instance_job_fn(payload->getValue<std::string>("className"));

        auto job = jobfn();
        job->from_json(payload->getObject("data"));
        return job;
    }

    /**
     * @brief Create a job json payload from object
     *
     * @tparam T job type
     * @param job job instance
     * @return Poco::JSON::Object::Ptr it's json payload
     */
    template <class T>
    static auto create_jobpayload(const T &job) -> Poco::JSON::Object::Ptr {
        Poco::JSON::Object::Ptr result(new Poco::JSON::Object);

        result->set("className", std::string(getTypeName<T>()));
        result->set("data", job.dump_json());

        return result;
    }

    template <class T>
    static auto recreate_jobpayload(const Poco::JSON::Object::Ptr &oldpayload,
                                    const T &job) -> Poco::JSON::Object::Ptr {
        Poco::JSON::Object::Ptr result(oldpayload);

        if (result) {
            result->set("data", job.dump_json());
        } else {
            result = create_jobpayload(job);
        }

        return result;
    }

    static auto default_instance() -> std::shared_ptr<JobsHandler>;

    /**
     * @brief Runs a job instance handle function
     *
     * @param newjob the job instance
     * @param outstream stdout stream
     * @param errstream stderr stream
     * @return jobStatus job status result
     */
    virtual auto handle(const std::shared_ptr<QueueableJob> &newjob,
                        std::ostream &outstream, std::ostream &errstream)
        -> jobStatus;

    virtual void saveJobLog(std::fstream &outstream, std::fstream &errstream,
                            datamap_t &datamap);

    virtual auto operator=(const JobsHandler &) -> JobsHandler & = default;
    virtual auto operator=(JobsHandler &&) -> JobsHandler & = default;

    JobsHandler() = default;
    JobsHandler(const JobsHandler &) = default;
    JobsHandler(JobsHandler &&) = default;

    virtual ~JobsHandler();

  protected:
    /**
     * @brief The jobs list, pair first: class name; pair second: the function
     * that instanciates the class
     *
     */
    std::unordered_map<std::string, job_instance_fn_t> joblist{};
};

} // namespace job

/**
 * @file WorkerMetricsCallback.hpp
 * @author Fabio Rossini Sluzala
 * @brief Interface para callback de métricas do worker de jobs
 * @version 0.1
 * @date 2024-12-19
 *
 * @copyright Copyright (c) 2024
 *
 */

namespace job {

/**
 * @brief Interface para callback de métricas do QueueWorker
 *
 * Esta interface permite capturar métricas durante o ciclo de vida dos jobs
 * sem alterar a lógica principal do processamento.
 */
class WorkerMetricsCallback {
  public:
    WorkerMetricsCallback() = default;
    WorkerMetricsCallback(const WorkerMetricsCallback &) = default;
    WorkerMetricsCallback(WorkerMetricsCallback &&) = delete;
    auto operator=(const WorkerMetricsCallback &)
        -> WorkerMetricsCallback & = default;
    auto operator=(WorkerMetricsCallback &&)
        -> WorkerMetricsCallback & = delete;
    virtual ~WorkerMetricsCallback();

    /**
     * @brief Chamado quando um job é adicionado à fila
     *
     * @param queue nome da fila
     * @param jobName nome da classe do job
     * @param jobUuid UUID único do job
     */
    virtual void onJobQueued(const std::string &queue,
                             const std::string &jobName,
                             const std::string &jobUuid) {
        (void)queue;
        (void)jobName;
        (void)jobUuid;
    }

    /**
     * @brief Chamado quando o processamento de um job inicia
     *
     * @param queue nome da fila
     * @param jobName nome da classe do job
     * @param jobUuid UUID único do job
     * @param tries número atual de tentativas
     * @return std::chrono::steady_clock::time_point timestamp de início
     */
    virtual auto onJobStarted(const std::string &queue,
                              const std::string &jobName,
                              const std::string &jobUuid, size_t tries)
        -> std::chrono::steady_clock::time_point {
        (void)queue;
        (void)jobName;
        (void)jobUuid;
        (void)tries;
        return std::chrono::steady_clock::now();
    }

    /**
     * @brief Chamado quando um job termina (sucesso ou falha)
     *
     * @param queue nome da fila
     * @param jobName nome da classe do job
     * @param jobUuid UUID único do job
     * @param result resultado do job
     * @param startTime timestamp de início (retornado por onJobStarted)
     * @param tries número final de tentativas
     */
    virtual void onJobCompleted(const std::string &queue,
                                const std::string &jobName,
                                const std::string &jobUuid, jobStatus result,
                                std::chrono::steady_clock::time_point startTime,
                                size_t tries) {
        (void)queue;
        (void)jobName;
        (void)jobUuid;
        (void)result;
        (void)startTime;
        (void)tries;
    }

    /**
     * @brief Chamado quando um job é reprocessado (retry)
     *
     * @param queue nome da fila
     * @param jobName nome da classe do job
     * @param jobUuid UUID único do job
     * @param tries número atual de tentativas
     * @param retryAfterSecs segundos para retry (0 se imediato)
     */
    virtual void onJobRetry(const std::string &queue,
                            const std::string &jobName,
                            const std::string &jobUuid, size_t tries,
                            int64_t retryAfterSecs) {
        (void)queue;
        (void)jobName;
        (void)jobUuid;
        (void)tries;
        (void)retryAfterSecs;
    }

    /**
     * @brief Chamado quando um job é removido permanentemente da fila
     *
     * @param queue nome da fila
     * @param jobName nome da classe do job
     * @param jobUuid UUID único do job
     * @param finalResult resultado final do job
     * @param totalTries número total de tentativas realizadas
     */
    virtual void onJobRemoved(const std::string &queue,
                              const std::string &jobName,
                              const std::string &jobUuid, jobStatus finalResult,
                              size_t totalTries) {
        (void)queue;
        (void)jobName;
        (void)jobUuid;
        (void)finalResult;
        (void)totalTries;
    }
};

} // namespace job

/**
 * @file SimpleConsoleMetrics.hpp
 * @author Fabio Rossini Sluzala
 * @brief Implementação simples de métricas que imprime no console
 * @version 0.1
 * @date 2024-12-19
 *
 * @copyright Copyright (c) 2024
 *
 */

namespace job {

/**
 * @brief Implementação simples de métricas que imprime informações no console
 *
 * Esta classe serve como exemplo de como implementar a interface de métricas.
 * Em uma implementação real, você poderia enviar as métricas para sistemas
 * como Prometheus, StatsD, ou bancos de dados.
 */
class SimpleConsoleMetrics : public WorkerMetricsCallback {
  public:
    ~SimpleConsoleMetrics() override;
    
    void onJobQueued(const std::string &queue, const std::string &jobName,
                     const std::string &jobUuid) override {
        std::cout << "[METRICS] Job enfileirado - Queue: " << queue
                  << ", Job: " << jobName << ", UUID: " << jobUuid << std::endl;
    }

    auto onJobStarted(const std::string &queue, const std::string &jobName,
                      const std::string &jobUuid, size_t tries)
        -> std::chrono::steady_clock::time_point override {
        auto startTime = std::chrono::steady_clock::now();

        std::cout << "[METRICS] Job iniciado - Queue: " << queue
                  << ", Job: " << jobName << ", UUID: " << jobUuid
                  << ", Tentativa: " << tries << std::endl;

        return startTime;
    }

    void onJobCompleted(const std::string &queue, const std::string &jobName,
                        const std::string &jobUuid, jobStatus result,
                        std::chrono::steady_clock::time_point startTime,
                        size_t tries) override {
        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            endTime - startTime);

        const char *statusStr = "";
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wswitch-default"
        switch (result) {
        case noerror:
            statusStr = "SUCESSO";
            break;
        case errorremove:
            statusStr = "ERRO_PERMANENTE";
            break;
        case errorretry:
            statusStr = "ERRO_RETRY";
            break;
        case errexcept:
            statusStr = "EXCEÇÃO";
            break;
        }
#pragma clang diagnostic pop

        std::cout << "[METRICS] Job concluído - Queue: " << queue
                  << ", Job: " << jobName << ", UUID: " << jobUuid
                  << ", Status: " << statusStr
                  << ", Duração: " << duration.count() << "ms"
                  << ", Tentativas: " << tries << std::endl;
    }

    void onJobRetry(const std::string &queue, const std::string &jobName,
                    const std::string &jobUuid, size_t tries,
                    int64_t retryAfterSecs) override {
        std::cout << "[METRICS] Job reagendado - Queue: " << queue
                  << ", Job: " << jobName << ", UUID: " << jobUuid
                  << ", Tentativas: " << tries
                  << ", Retry em: " << retryAfterSecs << "s" << std::endl;
    }

    void onJobRemoved(const std::string &queue, const std::string &jobName,
                      const std::string &jobUuid, jobStatus finalResult,
                      size_t totalTries) override {
        const char *statusStr = "";
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wswitch-default"
        switch (finalResult) {
        case noerror:
            statusStr = "SUCESSO";
            break;
        case errorremove:
            statusStr = "ERRO_PERMANENTE";
            break;
        case errorretry:
            statusStr = "ERRO_RETRY";
            break;
        case errexcept:
            statusStr = "EXCEÇÃO";
            break;
        }
#pragma clang diagnostic pop

        std::cout << "[METRICS] Job removido permanentemente - Queue: " << queue
                  << ", Job: " << jobName << ", UUID: " << jobUuid
                  << ", Status final: " << statusStr
                  << ", Total de tentativas: " << totalTries << std::endl;
    }
};

} // namespace job

namespace job {

class QueueWorker {
  protected:
    std::shared_ptr<JobsHandler> jobhandler;
    std::shared_ptr<GenericQueue> queueServiceInst;
    std::shared_ptr<ProcessHelper> processHelperInst;
    std::shared_ptr<WorkerMetricsCallback> metricsCallback;

    int queueTimeout{1}, retryInTimeout{0};
    int64_t jobLogExpireSeconds{3600};

    std::atomic<bool> running{true};
    std::atomic<bool> forkToHandle{false};
    std::atomic<bool> cleanSuccessfulJobsLogs{true};

    static auto allocateJobOutputStream(const Poco::JSON::Object::Ptr &json)
        -> std::pair<std::fstream, std::fstream>;

  public:
    void setProcessHelper(std::shared_ptr<ProcessHelper> pHelper) {
        processHelperInst = std::move(pHelper);
    }

    auto getProcessHelper() -> std::shared_ptr<ProcessHelper> {
        if (!processHelperInst) {
            processHelperInst = std::make_shared<ProcessHelper>();
        }

        return processHelperInst;
    }

    virtual auto process_retry_condition(
        const std::shared_ptr<QueueableJob> &job) -> jobStatus;

    /**
     * @brief Define o callback para métricas do worker
     *
     * @param callback callback que será chamado durante o processamento dos
     * jobs
     */
    void setMetricsCallback(std::shared_ptr<WorkerMetricsCallback> callback) {
        metricsCallback = std::move(callback);
    }

    /**
     * @brief Obtém o callback atual para métricas
     *
     * @return std::shared_ptr<WorkerMetricsCallback> callback atual ou nullptr
     */
    [[nodiscard]] auto
    getMetricsCallback() const -> std::shared_ptr<WorkerMetricsCallback> {
        return metricsCallback;
    }

    auto handle_job_run(const std::shared_ptr<QueueableJob> &newjob,
                        const Poco::JSON::Object::Ptr &json,
                        GenericQueue::datamap_t &datamap,
                        const std::string &jobname) -> jobStatus;

    /**
     * @brief instanciates and run the job
     * @todo improve the error catching design, log the tries
     *
     * param queue queue name
     * @param datamap all job data
     * @return jobStatus job result
     */
    auto work(const std::string & /*queue*/, GenericQueue::datamap_t &datamap,
              const std::string &jobname) -> jobStatus;

    auto fork_process() -> pid_t;

    /**
     * @brief Adds a job to the queue
     *
     * @tparam T job type
     * @param queue queue name
     * @param job job instance
     * @return std::string job uuid
     */
    template <class T>
    auto push(const std::string &queue, const T &job,
              std::chrono::system_clock::time_point scheduledAt = {})
        -> std::string {
        auto json = jobhandler->create_jobpayload(job);
        constexpr auto DEFAULT_UUID_SIZE = 36;
        constexpr size_t KEYSIZE = sizeof("job_instance:") + DEFAULT_UUID_SIZE;
        std::string jobuuid =
            Poco::UUIDGenerator::defaultGenerator().createOne().toString();

        std::string persistentkey;
        persistentkey.reserve(KEYSIZE);
        persistentkey = "job_instance:";
        persistentkey += jobuuid;

        json->set("uuid", jobuuid);

        queueServiceInst->setPersistentData(
            persistentkey, {{"tries", "0"},
                            {"maxtries", std::to_string(job.getMaxTries())},
                            {"payload", PocoJsonStringify::JsonToString(json)},
                            {"created_at_unixt", std::to_string(time(nullptr))},
                            {"className", std::string(job.getName())}});

        if (scheduledAt.time_since_epoch().count() != 0) {
            queueServiceInst->pushToLater(queue, persistentkey, scheduledAt);
        } else {
            queueServiceInst->push(queue, persistentkey);
        }

        // Callback de métricas para job enfileirado
        if (metricsCallback) {
            metricsCallback->onJobQueued(queue, job.getName(), jobuuid);
        }

        return jobuuid;
    }

    // void push(const std::string &queue, const Poco::JSON::Object::Ptr &json);
    auto pop(const std::string &queue, int timeout) -> std::string;

    /**
     * @brief Process the job result, re-adds in the queue if is errorretry
     *
     * @param queue queue name
     * @param jobname name of the job to the queue
     * @param workresult job run result
     */
    void process_job_result(
        const std::string &queue, const std::string &jobname,
        const std::unordered_map<std::string, std::string> &datamap,
        jobStatus workresult) {

        int64_t retryAfter = 0;

        // Extrair informações para métricas
        std::string jobClassName;
        std::string jobUuid;
        size_t tries = 0;

        auto classNameIt = datamap.find("className");
        if (classNameIt != datamap.end()) {
            jobClassName = classNameIt->second;
        }

        // Tentar extrair UUID do jobname (formato: "job_instance:UUID")
        if (jobname.starts_with("job_instance:")) {
            jobUuid = jobname.substr(13); // Remove "job_instance:"
        }

        auto triesIt = datamap.find("tries");
        if (triesIt != datamap.end()) {
            try {
                tries = std::stoull(triesIt->second);
            } catch (...) {
                tries = 0;
            }
        }

        switch (workresult) {
        case noerror:
            if (cleanSuccessfulJobsLogs) {
                queueServiceInst->delPersistentData(jobname);
            } else {
                queueServiceInst->setPersistentData(jobname, datamap);
                queueServiceInst->expire(jobname, jobLogExpireSeconds);
            }
            break;

        case errorremove:
            queueServiceInst->setPersistentData(jobname, datamap);
            queueServiceInst->expire(jobname, jobLogExpireSeconds);

            // Callback para job removido permanentemente
            if (metricsCallback && !jobClassName.empty()) {
                metricsCallback->onJobRemoved(queue, jobClassName, jobUuid,
                                              workresult, tries);
            }
            break;

        case errexcept:
        case errorretry:
            try {
                if (auto retryAfterOpt =
                        queueServiceInst->getPersistentDataField(
                            jobname, "retryAfter")) {
                    retryAfter = std::stoll(retryAfterOpt.value());
                }
            } catch (...) {
            }

            queueServiceInst->setPersistentData(jobname, datamap);

            // Callback para retry
            if (metricsCallback && !jobClassName.empty()) {
                metricsCallback->onJobRetry(queue, jobClassName, jobUuid, tries,
                                            retryAfter);
            }

            if (retryAfter == 0) {
                queueServiceInst->push(queue, jobname);
            } else {
                queueServiceInst->pushToLater(
                    queue, jobname,
                    std::chrono::system_clock::now() +
                        std::chrono::seconds(retryAfter));
            }
            break;
        }
    }

    auto getNumberOfPendentJobTypes(const std::string &queue)
        -> std::unordered_map<std::string, size_t> {
        auto jobList = queueServiceInst->getFullQueue(queue);
        std::unordered_map<std::string, size_t> result;

        for (const auto &jobName : jobList) {
            auto jobData = queueServiceInst->getPersistentData(jobName);

            ++result[jobData.at("className")];
        }

        return result;
    }

    template <class T>
    static auto getNumberOfJobsByT(
        const std::unordered_map<std::string, size_t> &data) -> size_t {
        return data.at(job::JobsHandler::getTypeName<T>());
    }

    auto do_one(const std::string &queue, const std::string &jobname) -> bool;

    /**
     * @brief Pop job from the queue and run it
     *
     * @param queue queue name
     * @return true has job in the queue and runned it
     * @return false queue empty
     */
    auto do_one(const std::string &queue) -> bool;

    /**
     * @brief Run jobs in loop until running is false
     *
     * @param queue queue name
     */
    void loop(const std::string &queue) {
        while (running) {
            do_one(queue);
        }
    }

    void setForkToHandleJob(bool forkstatus) { forkToHandle = forkstatus; }

    /**
     * @brief Should keep the completed jobs data in the persistent storage?
     *
     * @param value true keep the logs; false don't
     */
    void setCleanSuccessfulJobsLogs(bool value) {
        cleanSuccessfulJobsLogs = value;
    }

    /**
     * @brief Finished jobs should be keep in the persistent storage for how
     * many seconds after it's finished?
     *
     * @param value seconds in integer
     */
    void setJobFinishedExpireSeconds(int64_t value) {
        jobLogExpireSeconds = value;
    }

    virtual auto operator=(const QueueWorker &) -> QueueWorker & = delete;
    virtual auto operator=(QueueWorker &&) -> QueueWorker & = delete;

    QueueWorker(const QueueWorker &) = delete;
    QueueWorker(QueueWorker &&) = delete;

    QueueWorker(std::shared_ptr<JobsHandler> jobh,
                std::shared_ptr<GenericQueue> queueService);
    virtual ~QueueWorker();
};

} // namespace job
}
