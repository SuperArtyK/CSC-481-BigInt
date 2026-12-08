# CLion Workflow

A practical guide to Git, pull requests, and automated testing in CLion. For team rules and contribution requirements, see [Contributing](./CONTRIBUTING.md).

**Normal workflow:** Create branch → Develop → Build/test → Commit → Push → Pull request → Review → Merge.

**Remember:** Commit saves changes locally. Push uploads commits to GitHub. Neither automatically creates a pull request.

## 1. Create a feature branch

1. Use the branch widget in CLion to switch to `main` for independent work, or the parent feature branch for work depending on an unmerged PR.
2. Update it using **Git → Update Project** (`Ctrl+T`).
3. Open the branch widget and create a new branch from the selected base.
4. Enter a descriptive name, such as `feature/addition` or `fix/division`.
5. Enable **Checkout branch** and create the branch.

Confirm that the new branch is selected before making changes. For stacked work, note the immediate parent branch and its PR number; do not base dependent work directly on `main` if the prerequisite changes are not there yet.

**Important:** If you already have uncommitted changes, commit or safely preserve them before switching branches. You can also create and check out a new branch from your current branch to carry those changes over.

## 2. Build and run tests

Before committing or requesting review:

1. Select a CMake profile compatible with your compiler, such as `gcc-native-debug`, and ensure `BUILD_TESTING=ON`. On Windows, configure the MSVC toolchain and use the corresponding MSVC preset. See [the README](README.md) for the command-line equivalents and CI matrix.
2. Build the project using **Build → Build Project** (`Ctrl+F9`).
3. In the Run/Debug configuration selector, choose **All CTest** and click **Run** (`Shift+F10`).
4. Inspect the results in the test runner. All tests should pass.

If `All CTest` isn't available, reload CMake or look under **Run → Edit Configurations → CTest Application**. Ensure the configuration builds the necessary test targets (usually **All targets**) before running.

### Running individual tests

- Click the gutter icon beside a GoogleTest `TEST(...)` function to run or debug that test.
- Use **Rerun Failed Tests** in the test runner to repeat failures.
- When adding tests, place new `.cpp` files under the appropriate module's `tests/` directory. CMake discovers them automatically.
- GoogleTest is downloaded by CMake; no separate installation is needed.

The playground executables (`BigInt`, `BigInt_Math`, `EvaluatorDemo`) can be run separately using their own configurations. CTest builds and links these targets but does not execute their entry points. The Core diagnostic and resource-failure checks have dedicated test targets; use the CTest runner to include them in the test run.

### Module targets and configuration

CMake's `*_sources` INTERFACE targets propagate implementation sources and include directories into consuming executables. Core also exports C++23 and its diagnostic configuration. Do not manually add inherited Core source files to an executable that already links `BigInt_sources`. Use `src/` for reusable implementation, `private/` for executable-only code, and `tests/` for ordinary unit tests.

Diagnostics are disabled independently of the build type. To enable them, add `-DBIGINT_ENABLE_DIAGNOSTICS=ON` to a separate CMake profile's options and reload CMake. Use a different build directory for that profile; do not add conflicting `DEBUGMODE` definitions to individual files or consumers.

## 3. Commit and push changes

1. Open **Commit** (`Alt+0`).
2. Review the diff and select the intended files.
3. Enter a descriptive commit message and click **Commit**.
4. Choose **Git → Push** (`Ctrl+Shift+K`).
5. Verify that the destination is `origin/your-branch-name`, **not `origin/main`**.
6. Click **Push**.

You can make multiple commits and pushes on the same branch. Uncommitted changes are never included in a push.

## 4. Create a pull request

1. Push your feature branch.
2. Choose **Git → GitHub → Create Pull Request**, or open the repository on GitHub.
3. Set the base branch to `main` for independent work, or the immediate parent feature branch for stacked work. Set the head to your own branch. Verify the changed-files view contains only the intended changes.
4. Provide a title, a description of the changes, and how you tested them. Reference the parent PR for stacked work. Use `Refs #number` for related/partial work and `Closes #number` only for completed issues; automatic closure happens when closing work reaches the default branch.
5. Request team review. Use a **draft PR** for unfinished work.

New commits pushed to the feature branch automatically update the existing PR.

GitHub Actions runs CI for pull requests targeting `main` and pushes to `main`. Stacked PRs targeting other feature branches require local verification and can be tested using a manually dispatched workflow. Check workflow results and resolve failures before merging to `main`.

## 5. Review someone else's pull request

1. Open **Git → GitHub → View Pull Requests**.
2. Select the PR and examine its changed files and discussion.
3. Submit your review using **Approve**, **Request Changes**, or **Comment**.

To compile or test the changes without disturbing your current work, use a separate worktree:

1. Choose **Git → Fetch** to update remote branch information.
2. Open **Git (`Alt+9`) → Worktrees → New Worktree**.
3. Select the PR branch, typically `origin/feature-name`.
4. Choose a directory outside your existing project.
5. Open the new worktree in CLion and build/test it normally.

The worktree has its own working files, so your original project's uncommitted changes remain untouched. Do not push experimental changes to the author's branch without permission.

## 6. Merge and finish

Review dependent PRs in parent-first order. When the team agrees, approvals are present, discussions are resolved, and required CI passes for the PR targeting `main`:

1. Merge using the pull request interface in CLion or GitHub.
2. Retarget dependent PRs to the surviving base after their parent merges. Check changed files and commits; reconcile ancestry if necessary after a squash or rebase merge. Delete the completed feature branch only once dependents no longer need it.
3. Remove temporary review worktrees after confirming that they contain no work you need to keep.
4. Switch back to `main` and update it before starting independent work, or switch to the updated parent branch for dependent work.

Do not merge locally into `main` and push it as a substitute for a reviewed PR.

## 7. Preview and regenerate Doxygen

From the repository root, use Doxygen 1.18.0 and Graphviz to generate a preview into a separate directory. For example, from a Bash terminal:

```sh
doxy_preview=$(mktemp -d)
set -o pipefail
{
    cat Doxyfile
    printf '\nOUTPUT_DIRECTORY = "%s"\n' "$doxy_preview"
} | doxygen - 2>&1 | tee /tmp/bigint-doxygen.log
```

Open `html/index.html` under the preview directory and check the warnings, landing page, links and API pages. The repository README is the landing page once the updated Doxyfile is in use. For checked-in regeneration, follow [Contributing](CONTRIBUTING.md): normally use a separate stacked documentation PR for generated output, remove obsolete files, and keep source changes separate from generated files. Do not stage `docs/doxygen/` as part of unrelated code changes.

## Safety reminders

- Check your current branch before committing or pushing.
- Avoid switching branches with uncommitted changes unless you understand how Git will handle them.
- Never force-push to `main`.
- Reviewing a PR doesn't require checking out its branch.
- Use separate worktrees when testing other contributors' changes.
- Do not commit local build output or CLion workspace settings.

## References

- [CLion: Git branches](https://www.jetbrains.com/help/clion/manage-branches.html)
- [CLion: Commit and push](https://www.jetbrains.com/help/clion/commit-and-push-changes.html)
- [CLion: GitHub pull requests](https://www.jetbrains.com/help/clion/work-with-github-pull-requests.html)
- [CLion: Git worktrees](https://www.jetbrains.com/help/clion/use-git-worktrees.html)
- [CLion: CTest support](https://www.jetbrains.com/help/clion/ctest-support.html)
