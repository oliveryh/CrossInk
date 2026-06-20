#pragma once

#include "activities/Activity.h"

// Simple top-level menu listing available apps.
class AppsMenuActivity final : public Activity {
 public:
  explicit AppsMenuActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("AppsMenu", renderer, mappedInput) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  int selectorIndex = 0;

  void onCatFactsOpen();
};
