# Working on PHOSPHOR

- Read [CONTRIBUTING.md](CONTRIBUTING.md) for build commands and [PROJECT.md](PROJECT.md) for design decisions.
- Keep shared behavior in `src/core/`. Use `src/native/` for SDL and Pi integration and `web/` for browser APIs. Sequence random draws explicitly so GCC and WebAssembly render the same scene.
- Run `make test` for core or native changes. For shared rendering or controller changes, also run `make test-web-controller`. For browser changes, run `make web` before `node web/test.cjs`. Report skipped checks.
- GitHub Actions builds the site. Leave generated HTML and ZIP files out of commits.
- Use sample data in tests and screenshots. Keep private calendar addresses, location files, personal photos and health logs out of the repository.
- Use the [offline Pi lab](lab/README.md) for ARM64 tests. During an endurance trial, preserve the running Pi and its logs unless the user explicitly authorizes a change. Distinguish emulator results from physical hardware checks.
