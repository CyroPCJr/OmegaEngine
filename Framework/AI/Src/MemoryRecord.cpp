#include "Precompiled.h"
#include "MemoryRecord.h"

using namespace Omega::AI;

MemoryRecord& Omega::AI::FindOrCreate(MemoryRecords& records, uint64_t uniqueId)
{
    auto iter = std::find_if(records.begin(), records.end(), [&](const MemoryRecord& record)
    {
        return record.uniqueId == uniqueId; // Find a record
    });

    if (iter == records.end()) // Records are empty, so create an new record
    {
        MemoryRecord& record = records.emplace_back();
        record.uniqueId = uniqueId;
        return record;
    }
    return *iter;
}
