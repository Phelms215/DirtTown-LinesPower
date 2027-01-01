// The three parts of a factory's power hookup, as they stand on the map. What belongs together is worked out in net/plant.h
#pragma once
#include "net/plant.h"
#include "tags.h"
#include <cstdint>
#include <string>
#include <vector>

namespace plants {
void Open();
void Tick();
void Draw();                                                       // the wires from the frame down to the transformer
const std::vector<plant::Set>& All();                              // each part that stands is in one of them
const plant::Set* With(uint32_t id);                               // that part
bool Upright(const tags::Thing& t);                                // it stands, and is not on its side
}
