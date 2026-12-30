#include "company.h"
#include "../third_party/economy/economy.h"

namespace company {
static const EconomyApi* economy = nullptr;
void Join() { economy = EconomyBind(); }
bool WindowOpen() { return economy && economy->IsOpen(); }
void Paid(uintptr_t machine) { if (economy && machine) economy->Paid(machine); }
void Measure(const char* metric, double have) { if (economy) economy->Measure(metric, have); }
}
