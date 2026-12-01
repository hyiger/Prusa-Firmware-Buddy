#include "print_history.hpp"

#include <async_job/async_job.hpp>

namespace print_history {

void store_async(const Record &record) {
    static AsyncJob job;
    static Record stored_record;

    if (job.is_active()) {
        // The record is in use by the job
        return;
    }

    stored_record = record;
    job.issue([](AsyncJobExecutionControl &) {
        append(stored_record);
    });
}

} // namespace print_history
