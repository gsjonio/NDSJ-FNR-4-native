---
name: ps3-rsx
description: Follow a PS3 RSX submission through native GPU resources and validate a real frame.
---

# PS3 RSX

Identify the first observed FIFO submission or graphics import in the private trace. Use docs/architecture.md and the pinned candidate audit to locate the matching method decoder and Windows backend. Trace the bound surface, offsets, pitch, pixel format, byte order, shader inputs and synchronization through presentation. A dependency that precedes the first submission belongs in the startup investigation.

For a decoding change, reproduce the method or surface with original synthetic data and compare the expected pixels or resource transition. For a game frame, record evidence of the original draw sequence and presented image privately. Report resolution, frame timing and missing resources separately. Compare against a reference capture when available under the current authorization.

Use the single backend selected in the active spec. Record CPU and GPU timings for the same scene before changing pacing or optimizing. Keep shader binaries, captures and assets under local/.
