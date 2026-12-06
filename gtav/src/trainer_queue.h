// gtav - the trainer's request queue, between trainer.cpp (which fills it) and trainer_actions.cpp.
#pragma once

#include "trainer.h"

namespace gtav::trainer {

struct Request {
  Op op;
  int arg;
};

// Script thread: the oldest posted request; false when there is none.
bool Take(Request& out);

}  // namespace gtav::trainer
