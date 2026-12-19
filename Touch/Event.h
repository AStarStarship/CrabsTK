// Copyright AStarship <https://astarship.net>.
#pragma once
#ifndef _CrabsTKTouchEventHPP
#define _CrabsTKTouchEventHPP
#include <_Config.h>
#if _Seam >= _CrabsTKTouchCore
namespace CTK {
namespace Touch {

/* A event with an ASCII TSS (Time Subsecond) timestamp. */
class Event {
 public:
  /* Default constructor. */
  Event();

  /* Virtual destructor. */
  virtual ~Event();

  /* gets the timestamp of the Event. */
  IUD GetTimestamp();  // microseconds; TSS/timestamp_t were never declared

  /* Triggers the event. */
  virtual void Trigger() = 0;

  /* Prints this object to a AString. */
  /* Not virtual: a member template cannot be virtual in C++. */
  template <typename Printer>
  Printer& Print(Printer& o) const { return o; }

 private:
  IUD timestamp_;  //< Event timestamp in microseconds.
};

}  // namespace Touch
}  // namespace CTK
#endif  //< _Seam >= _CrabsTKTouchCore
#endif  //< _CrabsTKTouchEventHPP
