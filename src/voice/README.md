# Voice and patch model

This module will define the internal Reface DX patch representation and its
conversion to/from supported SysEx voice formats.

Keep protocol byte layout separate from the engine's runtime parameter
structures. Validate values at the boundary and preserve unknown/reserved bytes
where required for lossless round trips.
