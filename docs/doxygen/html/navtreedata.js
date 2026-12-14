/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "CSC_481-BigInt", "index.html", [
    [ "CSC-481-BigInt", "index.html", "index" ],
    [ "BigInteger — Software Requirements Specification", "d9/df7/md_docs_2SRS.html", [
      [ "1. Overview", "d9/df7/md_docs_2SRS.html#autotoc_md1-overview", null ],
      [ "2. User requirements", "d9/df7/md_docs_2SRS.html#autotoc_md2-user-requirements", null ],
      [ "3. BigInt requirements", "d9/df7/md_docs_2SRS.html#autotoc_md3-bigint-requirements", [
        [ "3.1 Values, construction, and decimal representation", "d9/df7/md_docs_2SRS.html#autotoc_md31-values-construction-and-decimal-representation", null ],
        [ "3.2 Arithmetic and comparisons", "d9/df7/md_docs_2SRS.html#autotoc_md32-arithmetic-and-comparisons", null ],
        [ "3.3 Shifts", "d9/df7/md_docs_2SRS.html#autotoc_md33-shifts", null ],
        [ "3.4 Value semantics", "d9/df7/md_docs_2SRS.html#autotoc_md34-value-semantics", null ],
        [ "3.5 Additional operations, formatting, and limb access", "d9/df7/md_docs_2SRS.html#autotoc_md35-additional-operations-formatting-and-limb-access", null ],
        [ "3.6 Normalization contract and API classification", "d9/df7/md_docs_2SRS.html#autotoc_md36-normalization-contract-and-api-classification", null ]
      ] ],
      [ "4. EvaluatorDemo requirements", "d9/df7/md_docs_2SRS.html#autotoc_md4-evaluatordemo-requirements", [
        [ "4.1 Expressions and assignments", "d9/df7/md_docs_2SRS.html#autotoc_md41-expressions-and-assignments", null ],
        [ "4.2 Variables and session state", "d9/df7/md_docs_2SRS.html#autotoc_md42-variables-and-session-state", null ],
        [ "4.3 Output and formatting", "d9/df7/md_docs_2SRS.html#autotoc_md43-output-and-formatting", null ],
        [ "4.4 Commands", "d9/df7/md_docs_2SRS.html#autotoc_md44-commands", null ],
        [ "4.5 Input handling and error recovery", "d9/df7/md_docs_2SRS.html#autotoc_md45-input-handling-and-error-recovery", null ],
        [ "4.6 Expression grammar", "d9/df7/md_docs_2SRS.html#autotoc_md46-expression-grammar", null ],
        [ "4.7 Example session", "d9/df7/md_docs_2SRS.html#autotoc_md47-example-session", null ]
      ] ],
      [ "5. Optional extensions", "d9/df7/md_docs_2SRS.html#autotoc_md5-optional-extensions", [
        [ "5.1 BigInt_Math", "d9/df7/md_docs_2SRS.html#autotoc_md51-bigint_math", null ],
        [ "5.2 Fractional-literal calculator mode", "d9/df7/md_docs_2SRS.html#autotoc_md52-fractional-literal-calculator-mode", null ]
      ] ],
      [ "6. Nonfunctional and project requirements", "d9/df7/md_docs_2SRS.html#autotoc_md6-nonfunctional-and-project-requirements", null ],
      [ "7. Verification", "d9/df7/md_docs_2SRS.html#autotoc_md7-verification", null ]
    ] ],
    [ "CLion Workflow", "d4/d0d/md_CLION__WORKFLOW.html", [
      [ "1. Create a feature branch", "d4/d0d/md_CLION__WORKFLOW.html#autotoc_md1-create-a-feature-branch", null ],
      [ "2. Build and run tests", "d4/d0d/md_CLION__WORKFLOW.html#autotoc_md2-build-and-run-tests", [
        [ "Running individual tests", "d4/d0d/md_CLION__WORKFLOW.html#running-individual-tests", null ],
        [ "Module targets and configuration", "d4/d0d/md_CLION__WORKFLOW.html#module-targets-and-configuration", null ]
      ] ],
      [ "3. Commit and push changes", "d4/d0d/md_CLION__WORKFLOW.html#autotoc_md3-commit-and-push-changes", null ],
      [ "4. Create a pull request", "d4/d0d/md_CLION__WORKFLOW.html#autotoc_md4-create-a-pull-request", null ],
      [ "5. Review someone else's pull request", "d4/d0d/md_CLION__WORKFLOW.html#autotoc_md5-review-someone-elses-pull-request", null ],
      [ "6. Merge and finish", "d4/d0d/md_CLION__WORKFLOW.html#autotoc_md6-merge-and-finish", null ],
      [ "7. Preview and regenerate Doxygen", "d4/d0d/md_CLION__WORKFLOW.html#autotoc_md7-preview-and-regenerate-doxygen", null ],
      [ "Safety reminders", "d4/d0d/md_CLION__WORKFLOW.html#safety-reminders", null ],
      [ "References", "d4/d0d/md_CLION__WORKFLOW.html#references", null ]
    ] ],
    [ "Contributing", "d2/dc1/md_CONTRIBUTING.html", [
      [ "Development workflow", "d2/dc1/md_CONTRIBUTING.html#development-workflow", [
        [ "Stacked pull requests", "d2/dc1/md_CONTRIBUTING.html#stacked-pull-requests", null ],
        [ "Issue references", "d2/dc1/md_CONTRIBUTING.html#issue-references", null ]
      ] ],
      [ "Testing requirements", "d2/dc1/md_CONTRIBUTING.html#testing-requirements", null ],
      [ "Source and build organization", "d2/dc1/md_CONTRIBUTING.html#source-and-build-organization", null ],
      [ "Doxygen documentation", "d2/dc1/md_CONTRIBUTING.html#doxygen-documentation", null ],
      [ "Code review", "d2/dc1/md_CONTRIBUTING.html#code-review", null ],
      [ "Repository rules", "d2/dc1/md_CONTRIBUTING.html#repository-rules", null ]
    ] ],
    [ "Todo List", "dd/da0/todo.html", null ],
    [ "Namespaces", "namespaces.html", [
      [ "Namespace List", "namespaces.html", "namespaces_dup" ],
      [ "Namespace Members", "namespacemembers.html", [
        [ "All", "namespacemembers.html", null ],
        [ "Functions", "namespacemembers_func.html", null ],
        [ "Variables", "namespacemembers_vars.html", null ]
      ] ]
    ] ],
    [ "Concepts", "concepts.html", null ],
    [ "Classes", "annotated.html", [
      [ "Class List", "annotated.html", "annotated_dup" ],
      [ "Class Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ],
      [ "Class Members", "functions.html", [
        [ "All", "functions.html", null ],
        [ "Functions", "functions_func.html", null ],
        [ "Variables", "functions_vars.html", null ],
        [ "Enumerations", "functions_enum.html", null ],
        [ "Related Symbols", "functions_rela.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ],
      [ "File Members", "globals.html", [
        [ "All", "globals.html", null ],
        [ "Functions", "globals_func.html", null ],
        [ "Variables", "globals_vars.html", null ],
        [ "Typedefs", "globals_type.html", null ],
        [ "Macros", "globals_defs.html", null ]
      ] ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"annotated.html",
"da/d5b/classBigInt.html#a8edccd25a50ff5ea287c7697973f8f1f"
];

const SYNCONMSG = 'click to disable panel synchronization';
const SYNCOFFMSG = 'click to enable panel synchronization';
const LISTOFALLMEMBERS = 'List of all members';