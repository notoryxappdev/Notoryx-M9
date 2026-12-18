// Board objects for MeshCore on the ThinkNode M9. See meshcore_target/target.h.

#include "meshcore_target/target.h"

#include <SPI.h>

M9Board board;
CustomLR1110 radio(new Module(m9::pins::kLoraCs, m9::pins::kLoraIrq, m9::pins::kLoraReset, m9::pins::kLoraBusy, SPI));
CustomLR1110Wrapper radio_driver(radio, board);
SensorManager sensors;
