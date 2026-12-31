---
name: hemocyte-blood
description: How to work with the Blood language in Hemocyte projects. Use when writing or reading Blood code, looking for its documentation, running into a bug or limit of Blood or one of its packages, reporting that, following up on a report, or moving to a newer version of Blood.
user-invocable: false
---

# Working with Blood

Blood is pre-alpha and changes often. What you remember about it is probably out of date, so look it up.

## Find documentation

Run these in the project's folder. There, `blood` uses the version that `workspace.blood` names. In another
folder it's the default of the computer, which can be older. If the project has a `scripts/blood.sh`, use that
instead of `blood`.

1. `blood guide` has the basics, and `blood guide list` the topics. Read `traps` before you write much code,
   and `std` for the standard library.
2. `blood show NAME` shows a function or type, `--docs` its documentation, and `--callers` who uses it.
3. `blood VERB -h` explains a command.
4. [Blood's repository](https://github.com/anomalyco/blood) has the source of `std` and the packages. Look at
   the tag of our version, `vX.Y.Z`. The branch `dev` has things that we don't have yet.

Don't write down Blood's syntax or its functions in our docs or skills. The guide always fits the version, and
a copy doesn't.

## When Blood gets in the way

First make sure that it's Blood. Make a small program that shows the problem without our code, and check the
guide for what should happen.

| Kind | What to do |
| --- | --- |
| **Security.** Safe code that corrupts memory or crashes without the message of a trap, input from outside that crashes or hangs one of Blood's packages, a leak, or a way around the limits of a package. Also if you aren't sure | Write nothing public: no issue, branch or comment. Tell the maintainer right away. Finish the parts of your task that don't show it, and ask before you push the rest |
| **Bug.** It does something else than its documentation or a standard says, or the compiler crashes on our own code | Track it, and suggest a report |
| **Got worse.** An older version was right or faster | The same, with the results of both versions |
| **Missing.** We need something that Blood can't do, also if the guide says so | Track it. Suggest a report only if there's no way around it, or that costs users speed or a feature |
| **Different.** Blood can do it, but in another way than we expected | Don't track it. If our code looks odd because of it, explain that in a comment that starts with `Blood:` |

For a bug, something that got worse or something missing, go on with your task. Work around the problem, and
give the workaround a comment with the number of our issue, such as `Blood: hemocyte/.github#12`. If it's
worth reporting, your final report has a draft of the text for Blood.

[references/issues.md](references/issues.md) says how to track a problem and how to report it to Blood. Never
post anything in Blood's repository before the maintainer has read the exact text and said yes. That includes
replies, and links, because GitHub shows our page in the issue that we link to. So write the number of a Blood
issue in backticks, such as `anomalyco/blood#12764`, and leave it out of titles and commit messages.

## A newer version

Move a project when the new version gives us something: a fix we wait for, a feature we need, better speed, or
a security fix. Each project moves by itself, but Limulus goes before Pagurus, which has it built in. Pagurus
keeps the release of Limulus that it uses if that builds with the new version. If not, it waits for a new one,
so say that in your report. Follow [references/upgrade.md](references/upgrade.md).
