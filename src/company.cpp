#include "company.h"
#include "jobs.h"
#include "../third_party/economy/economy.h"

namespace company {
static const EconomyApi* economy = nullptr;
void Join() {
    economy = EconomyBind();
    if (!economy) return;
    for (const char* m : jobs::METRICS) economy->Counts(m);
    economy->Lays("power.", jobs::Lay);
}
bool Playing() { return economy && economy->Founded(); }
bool WindowOpen() { return economy && economy->IsOpen(); }
void Paid(uintptr_t machine) { if (economy && machine) economy->Paid(machine); }
void Measure(const char* metric, double have) { if (economy) economy->Measure(metric, have); }
}
