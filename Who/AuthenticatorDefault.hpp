// Copyright AStarship <https://astarship.net>.
// In-memory authenticator for SubsecondDb-backed Who authentication.

#pragma once
#ifndef _CrabsTKWhoAuthenticatorDefaultHH
#define _CrabsTKWhoAuthenticatorDefaultHH

#include <_Config.h>
#if _Seam >= _CrabsTKWhoCore
#include "Global.h"
#include "Authenticator.hpp"
namespace CTK {
namespace Who {

// -------------------------------------------------------
// TAuthenticatorDefault — concrete in-memory authenticator
// -------------------------------------------------------

// Maximum lengths (tuned for SubsecondId-keyed micro-auth)
enum { HandleMaxDefault = CRABSTK_WHO_HANDLE_LENGTH_MAX };
enum { PasswordMaxDefault = 128 };

// A single table slot. A slot is OCCUPIED iff handle_text[0] != '\0' — the
// stored handle string is the authoritative occupancy flag, so a slot whose
// FNV-1a handle hash happens to be zero is still correctly occupied.
//
// Each slot keeps BOTH the handle (string + hash) and the password hash so
// that two distinct handles hashing to the same table index do not clobber
// each other: linear probing advances past an occupied slot whose handle
// does not match, and only overwrites a slot whose handle does match.
struct Slot {
  IUC handle_hash;                 // FNV-1a of the handle (fast probe match).
  IUC password_hash;               // FNV-1a of the password (occupied only).
  CHA handle_text[HandleMaxDefault + 1]; // NUL-terminated handle.
};

class TAuthenticatorDefault : public TAuthenticator {
 public:
  TAuthenticatorDefault(ISN capacity = CRABSTK_WHO_SESSION_TOTAL_DEFAULT);
  virtual ~TAuthenticatorDefault();

  // Validate a handle string. Returns nil if the handle is not registered,
  // otherwise the NUL-terminated handle. On success the handle's hash is
  // stored internally so a following PasswordInvalid() knows which user to
  // check.
  virtual const CHA* HandleIsValid(const CHA* handle) override;

  // Validate a password against the user last confirmed by HandleIsValid().
  // Returns nil if the password is correct, otherwise a NUL-terminated error
  // string. Returns nil if no handle was validated first (caller contract).
  virtual const CHA* PasswordInvalid(const CHA* password) override;

  // Register or re-register a handle + password pair.
  // Returns true on success, false if the handle is empty or the table is
  // full. Re-registering an existing handle updates its password.
  bool Intern(const CHA* handle, const CHA* password);

  // Gets the internal authenticator state for inspection (debugging).
  ISN Capacity() const { return capacity_; }
  ISN Count() const { return count_; }

  // True if the given handle is registered (does not affect PasswordInvalid
  // state). Useful for seed/verification tooling.
  bool HandleExists(const CHA* handle) const;

 private:
  // Probe from the bucket for `handle_hash` and return the index of the
  // occupied slot whose handle matches `handle`, or the index of the first
  // vacant slot (a spot where the handle *would* be inserted). `found` is
  // set true only if an occupied matching slot was located.
  ISN FindSlot(const CHA* handle, IUC handle_hash, bool& found) const;

  ISN capacity_;          // number of slots in the table.
  ISN count_;             // number of registered users.
  IUC last_handle_hash_;  // hash of the handle last confirmed by HandleIsValid.
  Slot* table_;           // open-addressing hash table.
};

// ---------------------------------------------------------------------------
// inline definitions (kept in the header for single-TU simplicity)
// ---------------------------------------------------------------------------

// FNV-1a 32-bit (matches TSession::HandleSet / the Who handle hash).
static IUC FNV1a(const CHA* s, ISN max_len) {
  IUC h = 2166136261u;
  ISN n = 0;
  while (n < max_len && s[n]) {
    h ^= (IUC)(IUA)s[n];
    h *= 16777619u;
    ++n;
  }
  return h;
}

// Bounded copy of a NUL-terminated string into a fixed slot.
static void WhoCopyString(CHA* dest, const CHA* src, ISN max_len) {
  ISN i = 0;
  while (i + 1 < max_len && src[i]) {
    dest[i] = src[i];
    ++i;
  }
  dest[i] = '\0';
}

// NUL-terminated string equality (no stdlib).
static bool WhoStringEquals(const CHA* a, const CHA* b) {
  for (ISN i = 0; ; ++i) {
    if (a[i] != b[i]) return false;
    if (a[i] == '\0') return true;
  }
}

inline TAuthenticatorDefault::TAuthenticatorDefault(ISN capacity)
    : capacity_(capacity > 0 ? capacity : CRABSTK_WHO_SESSION_TOTAL_DEFAULT),
      count_(0),
      last_handle_hash_(0),
      table_(_NilP) {
  // Value-initialise every slot to zero (empty handle -> vacant).
  table_ = new Slot[capacity_]();
}

inline TAuthenticatorDefault::~TAuthenticatorDefault() { delete[] table_; }

inline ISN TAuthenticatorDefault::FindSlot(const CHA* handle, IUC handle_hash,
                                           bool& found) const {
  ISN idx = (ISN)(handle_hash % (IUC)capacity_);
  for (ISN probe = 0; probe < capacity_; ++probe) {
    const Slot& s = table_[idx];
    if (s.handle_text[0] == '\0') {
      found = false;
      return idx;  // first vacant slot: insert point / not-found proof.
    }
    if (s.handle_hash == handle_hash && WhoStringEquals(s.handle_text, handle)) {
      found = true;
      return idx;
    }
    idx = (idx + 1) % capacity_;
  }
  found = false;
  return idx;  // table full (should not happen below the load-factor limit).
}

inline bool TAuthenticatorDefault::Intern(const CHA* handle,
                                          const CHA* password) {
  if (!handle || handle[0] == '\0' || !password) return false;
  IUC h = FNV1a(handle, HandleMaxDefault);
  IUC ph = FNV1a(password, PasswordMaxDefault);
  bool found = false;
  ISN idx = FindSlot(handle, h, found);
  Slot& s = table_[idx];
  if (found) {
    s.password_hash = ph;  // re-register: update the password only.
    return true;
  }
  if (s.handle_text[0] != '\0') return false;  // no free slot: table full.
  s.handle_hash = h;
  s.password_hash = ph;
  WhoCopyString(s.handle_text, handle, HandleMaxDefault + 1);
  ++count_;
  return true;
}

inline bool TAuthenticatorDefault::HandleExists(const CHA* handle) const {
  if (!handle || handle[0] == '\0') return false;
  IUC h = FNV1a(handle, HandleMaxDefault);
  bool found = false;
  FindSlot(handle, h, found);
  return found;
}

inline const CHA* TAuthenticatorDefault::HandleIsValid(const CHA* handle) {
  if (!handle || handle[0] == '\0') {
    last_handle_hash_ = 0;
    return _NilP;
  }
  IUC h = FNV1a(handle, HandleMaxDefault);
  bool found = false;
  FindSlot(handle, h, found);
  if (!found) {
    last_handle_hash_ = 0;
    return _NilP;
  }
  last_handle_hash_ = h;
  return handle;
}

inline const CHA* TAuthenticatorDefault::PasswordInvalid(const CHA* password) {
  if (last_handle_hash_ == 0) {
    // No handle validated first; per the interface the caller must call
    // HandleIsValid(). Nothing to check.
    return _NilP;
  }
  IUC target_hash = last_handle_hash_;
  if (!password || password[0] == '\0') {
    last_handle_hash_ = 0;
    return _NilP;
  }
  IUC ph = FNV1a(password, PasswordMaxDefault);
  ISN idx = (ISN)(target_hash % (IUC)capacity_);
  for (ISN probe = 0; probe < capacity_; ++probe) {
    const Slot& s = table_[idx];
    if (s.handle_text[0] == '\0') {
      last_handle_hash_ = 0;
      return password;  // handle vanished between the two calls.
    }
    if (s.handle_hash == target_hash) {
      last_handle_hash_ = 0;
      return (s.password_hash == ph) ? _NilP : password;
    }
    idx = (idx + 1) % capacity_;
  }
  last_handle_hash_ = 0;
  return password;  // not found
}

// ============================================================================
// Convenience: quick-auth for SubsecondDb integration
// ============================================================================

// Authenticate a SubsecondId + password combo against a process-wide default
// in-memory authenticator. The handle is derived from the SubsecondId (the
// lower 32 bits rendered as 8 hex digits). Returns true if both the derived
// handle and the password are valid.
inline bool QuickAuthSubsecondId(IUD subsecond_id, const CHA* password) {
  static const CHA hex[] = "0123456789abcdef";
  CHA handle[9];
  IUD low = subsecond_id & 0xFFFFFFFFu;
  for (ISN i = 0; i < 8; ++i) {
    handle[i] = hex[(low >> (4 * (7 - i))) & 0xF];
  }
  handle[8] = '\0';
  static TAuthenticatorDefault default_auth;
  if (default_auth.HandleIsValid(handle) == _NilP) return false;
  return default_auth.PasswordInvalid(password) == _NilP;
}

}  // namespace Who
}  // namespace CTK
#endif  // _Seam >= _CrabsTKWhoCore
#endif  // _CrabsTKWhoAuthenticatorDefaultHH
