# Project Structure
AsterKV is organized as a modular C++23 project.

## Top-level layout
```text
apps/           Executable applications.
cmake/          Reusable CMake modules.
docs/           Project documentation.
    release/    Release notes, release checklist, and known limitations.
include/        Public headers.
src/            Source code for internal and public libraries.
```

## Current applications
```text
apps/asterd     Server daemon with local stdin and TCP listen modes.
apps/astercli   Command-line client with local execution, single-command TCP mode, and TCP REPL mode.
apps/asterctl   Administrative control tool.
```

## Current libraries
```text
src/core        Core project-level utilities.
src/command     Command model and validation.
src/protocol    Protocol tokenizer/parser foundation.
src/storage     Storage engine interface and in-memory implementation.
src/execution   Command dispatching and response model.
src/protocol    Protocol tokenizer/parser and response serialization.
src/pipeline    Local in-process command pipeline.
src/network     The network library currently contains TCP endpoint parsing, TCP line server, and TCP cline client foundations.
src/server      Server runtime options, shutdown handling, and runtime wiring.
src/config      Server configuration file parsing and loading.
src/logging     Project logging facade backend by spdlog.
src/client      Client-side helpers, including protocol response parsing and rendering.
src/wal         Write-ahead log foundations, including record model, serialization, file writer, file reader, replay, and WAL-backed storage.
src/snapshot    Snapshot record model and serialization foundation.
```

The core library currently contains:
- version metadata;
- status/result error handling primitives.

The command library currently contains:
- command type definitions;
- command request representation;
- command name conversion;
- command argument count validation.

The protocol library currently contains:
- line-based command tokenizer;
- command line parser;
- conversion from protocol text to `CommandRequest`;
- serialization of command execution results.

The storage library currently contains:
- storage engine interface;
- in-memory key-value implementation;

The in-memory storage implementation is mutex-protected for concurrent TCP client workers.

The execution library currently contains:
- command response representation;
- command dispatcher;
- command execution against `StorageEngine`.

The pipeline library currently contains:
- local in-process command execution pipeline.

The network library currently contains:
- TCP endpoint representation and parsing;
- blocking TCP accept loop;
- thread-per-client TCP serving;
- graceful shutdown integration points.

The server library currently contains:
- TCP server runtime options;
- signal-based shutdown controller;
- default TCP server runtime wiring.

The configuration library currently contains:
- line-based server configuration parsing;
- server configuration file loading;
- conversion into `Server::TcpServerOptions`.

## Tests
```text
tests/headers           Public headers compile tests.
tests/command           Command model tests.
tests/protocol          Protocol parser and response serializer tests.
tests/storage           Storage tests.
tests/execution         Command dispatcher tests.
tests/pipeline          Local pipeline tests.
tests/network           Network unit-style tests.
tests/integration       Process-level integration smoke tests.
tests/server            Server runtime boundary tests.
tests/config            Configuration parser tests.
tests/logging           Logging facade tests.
tests/client            Client module tests.
tests/wal               WAL module tests.
tests/snapshot          Snapshot module tests.
```

## Planned future modules
The following modules are planned but not created yet:
```text
net             Linux networking and event loop.
protocol        Custom AsterKV wire protocol.
command         Command parsing and dispatching.
storage         In-memory and persistent storage engines.
wal             Write-ahead log.
snapshot        Snapshot writer and loader.
replication     Leader/follower replication.
raft            Raft consensus.
config          Configuration loading and validation.
```

They will be introduced step by step.
