#!/usr/bin/env bash
set -euo pipefail

if [[ ! ${1:-} =~ ^[a-zA-Z_][a-zA-Z_0-9]*$ ]]; then
    echo "Uso: $0 NomeDaClasse [TipoDeEntrada]" >&2
    exit 1
fi

job_class=$1
input_type=${2:-Poco::JSON::Object::Ptr}
module_prefix=${JOB_MODULE_PREFIX:-app.jobs}
mkdir -p src/jobs

cat > "src/jobs/$job_class.cppm" <<MODULE
module;

#include <iostream>
#include <string>
#include <utility>
#include <cppapiframework/jobs.inc>

export module $module_prefix.$job_class;

import cppapiframework.jobs;

export namespace job {
class $job_class : public QueueableJob {
    $input_type data{};

public:
    QUEUEABLE_SERIALIZE(data)

    [[nodiscard]] auto getName() const -> std::string override {
        return getTypeNameByInst(*this);
    }

    $job_class() = default;
    explicit $job_class($input_type input) : data(std::move(input)) {}

    void handle() override {
        // Implement the job here.
    }
};
}
MODULE
