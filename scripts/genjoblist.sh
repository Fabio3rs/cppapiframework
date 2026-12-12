#!/usr/bin/env bash
set -euo pipefail
shopt -s nullglob

module_prefix=${JOB_MODULE_PREFIX:-app.jobs}
jobs=(src/jobs/*.cppm)
mkdir -p src/autogen

{
    printf 'export module %s.registry;\n\n' "$module_prefix"
    echo 'import cppapiframework.jobs;'
    for source in "${jobs[@]}"; do
        sed -n 's/^export module \(.*\);$/import \1;/p' "$source"
    done
    printf '\nexport namespace autogen {\n'
    echo 'inline void registerJobs(job::JobsHandler &handler) {'
    for source in "${jobs[@]}"; do
        name=${source##*/}
        printf '    handler.register_job_handler<job::%s>();\n' "${name%.cppm}"
    done
    printf '}\n}\n'
} > src/autogen/jobslist.cppm
