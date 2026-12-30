`Remote` is a multi-track timeline editor (`host`) that can export size-optimized data files for use with a small and simple "C" replay.

During development, applications can connect to the editor and pull real time parameter updates via `replay_client.a` (see [test_minimal.c](tests/native/test_minimal.c) example).

For stand-alone deployment, timeline data can be exported / loaded and replayed by `replay.a` ([replay.h](replay/replay.h) / [replay.c](replay/replay.c)) (see [test_minimal.c](tests/native/test_minimal.c) example. Notice that this is the same code as with the editor-connected replay, just linked with a different replay library).

Parameter / object trees are described in structured `.rsd` (remote scene definition) text files (e.g. [project.rsd](remote_data/projects/test_5_fade_in/project.rsd)).

(todo) describe file format and features in detail

Bindings for the TKS language are available via the [tkreplay](replay/tkreplay/test.tks) plugin (e.g. for prototyping purposes). Take a look at the `test_5_fade_in` example project and notice how, just like with the "C" version of the replay, editor and standalone replay is toggled by simply changing the library the test is linked with (`lib:replay_client.tsl` for editor-connected replay, `lib:replay.tsl` for standalone replay).

The `replay` library is distributed under terms of the [MIT license](LICENSE).

![screenshot](images/screenshots/remote-30Dec2026.png)
