// test_onboarding_wizard.cpp — Tests for OnboardingWizard.

#include <stdio.h>
#include <string.h>

#include "unity.h"
#include "core/OnboardingWizard.h"

void setUp() {}
void tearDown() {}

static void test_add_step() {
  OnboardingWizard ow;
  TEST_ASSERT_TRUE(ow.addStep("wifi", "WiFi Setup", "Configure WiFi AP", true));
  TEST_ASSERT_EQUAL(1, (int)ow.count());
}

static void test_add_step_null_id() {
  OnboardingWizard ow;
  TEST_ASSERT_FALSE(ow.addStep(nullptr, "Title", "Desc", true));
}

static void test_add_step_duplicate() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  TEST_ASSERT_FALSE(ow.addStep("wifi", "Another", "Desc", false));
}

static void test_start_step() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  TEST_ASSERT_TRUE(ow.startStep("wifi"));
  const SetupStep *s = ow.stepAt(0);
  TEST_ASSERT_EQUAL(SetupStepStatus::IN_PROGRESS, s->status);
}

static void test_complete_step() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.startStep("wifi");
  TEST_ASSERT_TRUE(ow.completeStep("wifi"));
  const SetupStep *s = ow.stepAt(0);
  TEST_ASSERT_EQUAL(SetupStepStatus::COMPLETED, s->status);
}

static void test_skip_optional_step() {
  OnboardingWizard ow;
  ow.addStep("theme", "Theme", "Pick a theme", false);
  TEST_ASSERT_TRUE(ow.skipStep("theme"));
  const SetupStep *s = ow.stepAt(0);
  TEST_ASSERT_EQUAL(SetupStepStatus::SKIPPED, s->status);
}

static void test_skip_required_rejected() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  TEST_ASSERT_FALSE(ow.skipStep("wifi"));
}

static void test_fail_step() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  TEST_ASSERT_TRUE(ow.failStep("wifi"));
  const SetupStep *s = ow.stepAt(0);
  TEST_ASSERT_EQUAL(SetupStepStatus::FAILED, s->status);
}

static void test_reset_step() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.completeStep("wifi");
  TEST_ASSERT_TRUE(ow.resetStep("wifi"));
  TEST_ASSERT_EQUAL(SetupStepStatus::PENDING, ow.stepAt(0)->status);
}

static void test_progress_all_complete() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.addStep("pass", "Password", "Desc", true);
  ow.completeStep("wifi");
  ow.completeStep("pass");
  SetupProgress p = ow.progress();
  TEST_ASSERT_EQUAL(2, (int)p.completedSteps);
  TEST_ASSERT_EQUAL(0, (int)p.pendingSteps);
  TEST_ASSERT_TRUE(p.allRequiredDone);
  TEST_ASSERT_EQUAL(100, p.percentComplete);
}

static void test_progress_partial() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.addStep("theme", "Theme", "Desc", false);
  ow.completeStep("wifi");
  SetupProgress p = ow.progress();
  TEST_ASSERT_EQUAL(1, (int)p.completedSteps);
  TEST_ASSERT_EQUAL(1, (int)p.pendingSteps);
  TEST_ASSERT_TRUE(p.allRequiredDone);
  TEST_ASSERT_EQUAL(50, p.percentComplete);
}

static void test_progress_with_skipped() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.addStep("theme", "Theme", "Desc", false);
  ow.completeStep("wifi");
  ow.skipStep("theme");
  SetupProgress p = ow.progress();
  TEST_ASSERT_TRUE(p.allRequiredDone);
  TEST_ASSERT_EQUAL(100, p.percentComplete);
}

static void test_current_step_in_progress() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.addStep("pass", "Password", "Desc", true);
  ow.startStep("pass");
  const SetupStep *c = ow.currentStep();
  TEST_ASSERT_NOT_NULL(c);
  TEST_ASSERT_EQUAL_STRING("pass", c->id);
}

static void test_current_step_next_pending() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.addStep("pass", "Password", "Desc", true);
  ow.completeStep("wifi");
  const SetupStep *c = ow.currentStep();
  TEST_ASSERT_NOT_NULL(c);
  TEST_ASSERT_EQUAL_STRING("pass", c->id);
}

static void test_is_complete() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.completeStep("wifi");
  TEST_ASSERT_TRUE(ow.isComplete());
}

static void test_reset_all() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.addStep("pass", "Password", "Desc", true);
  ow.completeStep("wifi");
  ow.completeStep("pass");
  ow.resetAll();
  TEST_ASSERT_EQUAL(SetupStepStatus::PENDING, ow.stepAt(0)->status);
  TEST_ASSERT_EQUAL(SetupStepStatus::PENDING, ow.stepAt(1)->status);
}

static void test_step_at_out_of_range() {
  OnboardingWizard ow;
  TEST_ASSERT_NULL(ow.stepAt(0));
}

static void test_export_json() {
  OnboardingWizard ow;
  ow.addStep("wifi", "WiFi", "Desc", true);
  ow.completeStep("wifi");
  char buf[512];
  size_t len = ow.exportJson(buf, sizeof(buf));
  TEST_ASSERT_TRUE(len > 0);
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"wifi\""));
  TEST_ASSERT_NOT_NULL(strstr(buf, "\"progress\":"));
}

static void test_export_json_null() {
  OnboardingWizard ow;
  TEST_ASSERT_EQUAL(0, (int)ow.exportJson(nullptr, 100));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_add_step);
  RUN_TEST(test_add_step_null_id);
  RUN_TEST(test_add_step_duplicate);
  RUN_TEST(test_start_step);
  RUN_TEST(test_complete_step);
  RUN_TEST(test_skip_optional_step);
  RUN_TEST(test_skip_required_rejected);
  RUN_TEST(test_fail_step);
  RUN_TEST(test_reset_step);
  RUN_TEST(test_progress_all_complete);
  RUN_TEST(test_progress_partial);
  RUN_TEST(test_progress_with_skipped);
  RUN_TEST(test_current_step_in_progress);
  RUN_TEST(test_current_step_next_pending);
  RUN_TEST(test_is_complete);
  RUN_TEST(test_reset_all);
  RUN_TEST(test_step_at_out_of_range);
  RUN_TEST(test_export_json);
  RUN_TEST(test_export_json_null);
  return UNITY_END();
}
