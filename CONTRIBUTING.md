# Contributing

We use **feature branches, pull requests, code reviews, and automated tests** to maintain the project.

## Development workflow

1. **Create a branch.** Start from an up-to-date `main` for independent work, or from the required parent feature branch for dependent work. Use a separate branch for each feature, bug fix, or task.
2. **Develop and commit.** Make focused changes and commit regularly. Push your branch to GitHub whenever needed.
3. **Build and test.** Verify that the project builds and all relevant CTest tests pass locally before requesting review. Add or update unit tests when changing functionality.
4. **Open a pull request.** Target the branch on which the work depends (normally `main`), describe your changes, reference relevant issues, and explain how you tested them. Use a draft PR if the changes aren't ready for review.
5. **Review and revise.** Discuss feedback in the PR. Make corrections on the same branch and push them to update the PR automatically.
6. **Merge.** Merge only after the team agrees, review requirements are met, all discussions are resolved, and CI passes. Merge through the GitHub or CLion PR interface, not by pushing directly to `main`.

After merging, update your local branches. Delete a completed feature branch only after any dependent pull requests have been retargeted and no longer need it.

### Stacked pull requests

Use a stack when a task depends on changes that have not yet merged. For example, an independent branch `features/core` targets `main`; a dependent branch `features/core-tests` starts from `features/core` and targets it in its own PR.

- Keep each PR focused on the changes relative to its immediate base. Reference the parent PR (for example, `Stacked on #42`) and explain the dependency.
- Review the parent before merging its dependents. Coordinate updates with the authors if a parent changes during review.
- After the parent merges, retarget the child PR to the appropriate surviving base, normally `main` for the next PR in the stack. Check its changed files and commit list; if a squash or rebase merge changed ancestry, reconcile the child's branch with the new base before merging. Do not assume retargeting alone removes duplicated changes.
- Preserve dependent branches until they are reviewed, retargeted and integrated. Avoid force-pushing shared branches without coordination.
- Run relevant tests locally for stacked PRs. Automatic CI currently runs on PRs targeting `main` and pushes to `main`, not on arbitrary feature-to-feature PRs; the workflow can also be dispatched manually. Verify required CI after retargeting to `main` before merging.

### Issue references

Use `Refs #number` for partial work, related changes or prerequisites. Use `Closes #number` only when the PR fulfills the issue's acceptance criteria. GitHub's automatic closure keywords take effect when the closing work is merged into the default branch; a stacked PR targeting another feature branch does not automatically close the issue at that stage. Ensure the final default-branch integration closes the issue, or close it explicitly after verifying completion.

## Testing requirements

- **All automated tests must pass** before merging, including the required GitHub CI checks.
- GitHub Actions uses GCC and Clang Debug/AddressSanitizer and Release configurations on Linux, and MSVC Debug and Release on Windows. See [the README](README.md) for the exact presets and commands.
- New functionality and bug fixes should include appropriate unit tests.
- Ordinary unit tests belong in the relevant subproject's `tests/` directory and are automatically discovered through CMake and GoogleTest. Core diagnostic and allocation-failure tests have dedicated targets and must remain isolated as configured.
- Playground `main.cpp` files are for development and experimentation. They must compile successfully but are not executed by automated CI.

## Source and build organization

The module `*_sources` targets are CMake INTERFACE targets. They propagate implementation source files and headers to each consuming executable, not a separately compiled static or shared library. Core's `BigInt_sources` also exports the C++23 requirement and selected diagnostic configuration.

- Place reusable implementation in `src/` and public headers in `include/`.
- Keep executable-only implementation in `private/` and the executable entry point in `main.cpp`.
- `BigInt_Math_sources` depends on Core; `EvaluatorDemo_sources` depends on the library targets. Core does not depend on either extension.
- Do not add inherited source files a second time to a consuming target, or mix isolated test allocators or diagnostic configurations into production targets.
- Keep `BUILD_TESTING=ON` for development and use `BUILD_TESTING=OFF` when tests are not needed.

## Doxygen documentation

Update API comments alongside the code they describe, and update the SRS when a contract changes. Preview Doxygen locally and review warnings; do not suppress unrelated warnings to make a task appear complete.

Normally, commit source/comment and Doxyfile changes in their own focused PR and regenerate the checked-in `docs/doxygen/` output in a separate documentation PR based on the source changes (or their merged base). This keeps generated diffs out of implementation reviews. If a team-agreed documentation-only PR includes regeneration, keep the generated output in distinct commits.

Generate using the repository Doxyfile from the repository root; use Doxygen 1.18.0 for consistency with the existing output and Graphviz for diagrams. Start with clean output so obsolete generated files are removed. Review the new index, API pages, links and warnings before committing generated changes. Do not hand-edit generated HTML. Explicitly record any known warnings deferred to another task.

## Code review

- Everyone should review proposed changes or explicitly indicate that they have no objections.
- At least **one approval** is required by repository rules. This is a minimum, not a substitute for team agreement.
- Do not merge while there are unresolved objections or requested changes.
- Keep review discussions in the pull request so decisions remain visible.
- Do not modify or push to another contributor's branch without their agreement.

## Repository rules

- Do not directly push ordinary development changes to `main`.
- Do not force-push to `main` or bypass the normal review process.
- The repository owner retains an administrative bypass for exceptional maintenance or recovery, but follows the same PR and review process during normal development.
- Prefer small, focused pull requests that are straightforward to review and test.

For practical Git, GitHub, and testing instructions in CLion, see [CLion Workflow](CLION_WORKFLOW.md).
