// Copyright 2026 Google LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     https://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "internal/test/fake_single_thread_executor.h"

#include "gtest/gtest.h"
#include "absl/time/time.h"

namespace nearby {
namespace {

TEST(FakeSingleThreadExecutorTest, ExecuteDefersUntilRunAllExecutables) {
  int count = 0;
  bool on_executor_in_named = false;
  bool on_executor_in_unnamed = false;
  bool on_executor_in_delayed = false;
  FakeSingleThreadExecutor executor;

  EXPECT_FALSE(executor.IsRunningOnExecutor());
  EXPECT_FALSE(executor.Execute(nullptr));
  EXPECT_FALSE(executor.Execute("empty", nullptr));
  EXPECT_FALSE(executor.DelayedExecute(absl::Seconds(1), nullptr));
  EXPECT_TRUE(executor.Execute("first", [&]() {
    on_executor_in_named = executor.IsRunningOnExecutor();
    count += 1;
  }));
  EXPECT_TRUE(executor.Execute([&]() {
    on_executor_in_unnamed = executor.IsRunningOnExecutor();
    count *= 10;
  }));
  EXPECT_TRUE(executor.DelayedExecute(absl::Seconds(1), [&]() {
    on_executor_in_delayed = executor.IsRunningOnExecutor();
    count += 5;
  }));
  EXPECT_EQ(count, 0);
  EXPECT_FALSE(executor.IsRunningOnExecutor());

  executor.RunAllExecutables();
  EXPECT_EQ(count, 15);
  EXPECT_TRUE(on_executor_in_named);
  EXPECT_TRUE(on_executor_in_unnamed);
  EXPECT_TRUE(on_executor_in_delayed);
  EXPECT_FALSE(executor.IsRunningOnExecutor());
}

TEST(FakeSingleThreadExecutorTest, ExecuteImmediatelyRunsNonEmptyTasks) {
  int count = 0;
  FakeSingleThreadExecutor executor;
  executor.SetRunExecutablesImmediately(true);

  EXPECT_FALSE(executor.Execute(nullptr));
  EXPECT_FALSE(executor.Execute("empty", nullptr));
  EXPECT_TRUE(executor.Execute("immediate", [&count]() { count = 42; }));
  EXPECT_EQ(count, 42);
}

TEST(FakeSingleThreadExecutorTest, ShutdownRunsPendingTasksAndRejectsNewWork) {
  int count = 0;
  FakeSingleThreadExecutor executor;

  EXPECT_TRUE(executor.Execute([&count]() { count += 1; }));
  EXPECT_TRUE(
      executor.DelayedExecute(absl::Seconds(5), [&count]() { count += 2; }));
  EXPECT_EQ(count, 0);

  executor.Shutdown();
  EXPECT_EQ(count, 3);
  EXPECT_FALSE(executor.Execute([]() {}));
  EXPECT_FALSE(executor.Execute("post", []() {}));
  EXPECT_FALSE(executor.DelayedExecute(absl::Seconds(1), []() {}));
}

}  // namespace
}  // namespace nearby
