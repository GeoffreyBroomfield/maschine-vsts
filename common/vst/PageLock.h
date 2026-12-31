// SPDX-License-Identifier: MIT
// Copyright (c) 2026 inMusic NI GmbH

#pragma once

#include <cstddef>

namespace lab::vst {

/// Locks the shared object's own readable mappings in memory, once per load. On MASCHINE+ the
/// plug-in lives on the SD card, and pages left idle are reclaimed; faulting them back in on the
/// audio thread overruns the buffer. This is a no-op outside Linux.
void lockLibraryPages();

/// Locks the pages containing an instance object. Keep the object page-aligned if you intend to
/// lock only its own pages. Returns true when the pages are locked. A no-op outside Linux.
/// `mlock` is best-effort: a host with a low RLIMIT_MEMLOCK can refuse it, and the return value
/// reports that refusal while the plug-in continues normally.
bool lockInstance(const void *object, size_t size);
void unlockInstance(const void *object, size_t size);

} // namespace lab::vst
