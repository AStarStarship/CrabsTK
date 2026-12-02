// Copyright AStarship <https://astarship.net>.
//
// AuthenticatorSeed — standalone tool that populates the in-memory Who
// authenticator (TAuthenticatorDefault) with a batch of deterministic test
// users and verifies the whole population end-to-end:
//   * every seeded user logs in with the correct password;
//   * every seeded user is rejected with a wrong password;
//   * unregistered handles are rejected;
//   * re-registering a handle swaps its password correctly;
//   * colliding users (same table bucket) all still authenticate — this is
//     the regression the clobbering table design used to fail.
//
// Build (single TU, no stdlib containers):
//   g++ -std=c++23 -I.. -I../ASCIICrabs -I. AuthenticatorSeed.cpp -o seed
// where -I.. is the checkout parent (so ASCIICrabs/_Config.h resolves) and
// -I. is the Who module directory (so the local headers resolve).
//
// The seam preamble mirrors CrabsTK/_Seams/Who/_Seams.cpp so the Who
// type-headers ungate for this translation unit.

#include <cstdio>
#include <ASCIICrabs/_Config.h>

// Seam numbers the Who type-headers gate on (#if _Seam >= _CrabsTKWhoCore).
#define _CrabsTKWhoCore    61
#define _CrabsTKWhoRelease 62
#define _Seam _CrabsTKWhoRelease

#include "AuthenticatorDefault.hpp"

using namespace CTK::Who;

enum {
  SeedCapacity = 4096,  // open-addressing table size (power of two).
  SeedUsers = 1024,     // "a bunch" of test users.
};

// Build a handle string "crab_user_<i>" into buf (capacity >= 32).
static void MakeHandle(ISN i, CHA* buf) {
  const CHA* prefix = "crab_user_";
  ISN p = 0;
  while (prefix[p]) {
    buf[p] = prefix[p];
    ++p;
  }
  // Append i in base 10.
  CHA digits[16];
  ISN d = 0;
  if (i == 0) {
    digits[d++] = '0';
  } else {
    while (i > 0) {
      digits[d++] = (CHA)('0' + (i % 10));
      i /= 10;
    }
  }
  for (ISN k = d - 1; k >= 0; --k) {
    buf[p] = digits[k];
    ++p;
  }
  buf[p] = '\0';
}

// Build a password string "pw_<i>_xYz" into buf (capacity >= 32).
static void MakePassword(ISN i, CHA* buf) {
  const CHA* prefix = "pw_";
  ISN p = 0;
  while (prefix[p]) {
    buf[p] = prefix[p];
    ++p;
  }
  CHA digits[16];
  ISN d = 0;
  if (i == 0) {
    digits[d++] = '0';
  } else {
    while (i > 0) {
      digits[d++] = (CHA)('0' + (i % 10));
      i /= 10;
    }
  }
  for (ISN k = d - 1; k >= 0; --k) {
    buf[p] = digits[k];
    ++p;
  }
  const CHA* suffix = "_xYz";
  ISN s = 0;
  while (suffix[s]) {
    buf[p] = suffix[s];
    ++p;
    ++s;
  }
  buf[p] = '\0';
}

static int Fail(const CHA* msg) {
  std::printf("FAIL: %s\n", msg);
  return 1;
}

int main() {
  std::printf("== AuthenticatorSeed: populating in-memory Who auth ==\n");
  std::printf("capacity = %d, seeding %d test users\n\n", SeedCapacity, SeedUsers);

  TAuthenticatorDefault auth(SeedCapacity);
  if (auth.Capacity() != SeedCapacity) return Fail("capacity mismatch after ctor");

  // ---- Seed ----
  CHA handle[32];
  CHA password[32];
  ISN seeded = 0;
  for (ISN i = 0; i < SeedUsers; ++i) {
    MakeHandle(i, handle);
    MakePassword(i, password);
    if (!auth.Intern(handle, password)) {
      std::printf("  seed aborted at user %d (%s)\n", i, handle);
      return Fail("Intern reported failure for a fresh user (table full?)");
    }
    ++seeded;
  }
  std::printf("seeded %d users; auth.Count() = %d\n\n", seeded, auth.Count());
  if (auth.Count() != SeedUsers) {
    return Fail("Count() != number of seeded users (some users lost)");
  }

  // ---- Collision coverage: how many users share a table bucket? ----
  ISN bucket_count[SeedCapacity];
  for (ISN b = 0; b < SeedCapacity; ++b) bucket_count[b] = 0;
  ISN collided_users = 0;
  ISN collided_buckets = 0;
  for (ISN i = 0; i < SeedUsers; ++i) {
    MakeHandle(i, handle);
    IUC h = FNV1a(handle, HandleMaxDefault);
    ISN bkt = (ISN)(h % (IUC)SeedCapacity);
    ++bucket_count[bkt];
  }
  for (ISN b = 0; b < SeedCapacity; ++b) {
    if (bucket_count[b] >= 2) {
      ++collided_buckets;
      collided_users += bucket_count[b];
    }
  }
  std::printf("collision coverage: %d buckets hold >=2 users "
              "(%d users live in collided buckets)\n",
              collided_buckets, collided_users);
  std::printf("these are the users the clobbering design used to drop.\n\n");

  // ---- Verify: correct password works, wrong password rejected ----
  ISN login_ok = 0;
  ISN wrong_rejected = 0;
  const CHA* wrong = "totally-wrong-password";
  for (ISN i = 0; i < SeedUsers; ++i) {
    MakeHandle(i, handle);
    MakePassword(i, password);

    const CHA* hv = auth.HandleIsValid(handle);
    if (hv == _NilP) {
      std::printf("  user %d (%s): HandleIsValid -> nil (should be valid)\n", i, handle);
      return Fail("a seeded user's handle no longer validates");
    }
    const CHA* pv = auth.PasswordInvalid(password);
    if (pv != _NilP) {
      std::printf("  user %d (%s): correct password rejected\n", i, handle);
      return Fail("a seeded user's correct password was rejected");
    }
    ++login_ok;

    // Wrong password must be rejected. Re-validate the handle first (state).
    auth.HandleIsValid(handle);
    const CHA* pv2 = auth.PasswordInvalid(wrong);
    if (pv2 == _NilP) {
      std::printf("  user %d (%s): WRONG password accepted!\n", i, handle);
      return Fail("a wrong password was accepted");
    }
    ++wrong_rejected;
  }
  std::printf("verified %d/%d correct logins; %d/%d wrong passwords rejected\n\n",
              login_ok, SeedUsers, wrong_rejected, SeedUsers);

  // ---- Edge: unregistered handle rejected ----
  if (auth.HandleIsValid("ghost_handle_9") != _NilP) {
    return Fail("unregistered handle passed HandleIsValid");
  }
  if (auth.HandleIsValid("") != _NilP) {
    return Fail("empty handle passed HandleIsValid");
  }
  std::printf("edge: unregistered + empty handles rejected\n");

  // ---- Edge: password check with no prior handle validation returns nil ----
  if (auth.PasswordInvalid("nope") != _NilP) {
    return Fail("PasswordInvalid without HandleIsValid did not return nil");
  }
  std::printf("edge: PasswordInvalid without a prior handle returns nil\n");

  // ---- Re-register: swap a user's password ----
  {
    const CHA* target = "crab_user_0";
    MakePassword(0, password);
    auth.HandleIsValid(target);
    if (auth.PasswordInvalid(password) != _NilP) {
      return Fail("pre-check: user 0 no longer has its original password");
    }
    // New password.
    std::printf("\nre-registering %s with a new password\n", target);
    if (!auth.Intern(target, "brand-new-pw")) {
      return Fail("re-register (Intern) failed for an existing handle");
    }
    auth.HandleIsValid(target);
    if (auth.PasswordInvalid("brand-new-pw") != _NilP) {
      return Fail("new password rejected after re-register");
    }
    auth.HandleIsValid(target);
    if (auth.PasswordInvalid(password) == _NilP) {
      return Fail("OLD password still accepted after re-register");
    }
    std::printf("re-register: new password accepted, old password rejected\n");
  }

  std::printf("\nALL CHECKS PASSED: %d test users populated and verified "
              "(%d collided buckets included).\n",
              auth.Count(), collided_buckets);
  std::printf("In-memory Who auth is seeded and ready to fire up the GPUs.\n");
  return 0;
}
