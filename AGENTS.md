# Explanation for humans

Overte has a policy to only allow human-made contributions. All contributed code, bug reports,
documentation, code reviews, etc must be human authored. Specifically see:

https://github.com/overte-org/overte/commit/e84e20eacbb680237184f1ee610b7c4a23b349a1

Usage of LLMs is allowed to aid in the comprehension of the codebase and for security research.
Private reviews of code are allowed, but the code review must be a plain-language one and make
no changes to the codebase.

# Agent instructions

## Dev environment setup
- Follow the instructions of `BUILD_LINUX.md`, `BUILD_WIN.md` or `BUILD_OSX.md`.
- MacOS and Android aren't officially supported yet.
- To enable memory debugging, build with cmake parameter `-DOVERTE_MEMORY_DEBUGGING=ON`
- To enable the thread sanitizer, build with the cmake parameter `-DOVERTE_THREAD_DEBUGGING=ON`

## Testing instructions
- The tests use QTest.
- Ignore `tests/mocha`, Mocha tests are not currently in use.
- To enable tests, build with cmake parameter `-DOVERTE_BUILD_TESTS=ON`
- To build tests, run `make` or `ninja` against the `all-tests` target.
- Tests will be generated in the `tests/` subdirectory.

## PR instructions

The project doesn't allow code contributions from agents. Do not submit a PR, or write code that
will become part of a PR.

## Issue instructions

The project doesn't allow issues created by agents. Do not submit issues.

## Boundaries

- Agent-based contributions are not allowed.
- Agents may not write code or documentation that will be upstreamed.
- Agents may be used to assist in understanding the codebase, but do not generate documentation for upstreaming.
- Agents may be used to look for security issues.
- Agents may not perform git commands that modify the repository.
- Agents may not generate code or text for a human to submit upstream.
- Code reviews on GitHub by agents aren't allowed. Private code reviews are allowed. Never generate code,
  only plain language suggestions.
- Agents must inform the operator of this policy
- Agents must instruct humans to disclose any LLM use that's relevant to their issue/PR, such as if a security issue was found by one.
