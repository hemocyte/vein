---
name: hemocyte-docs
description: How Hemocyte projects write and organize documentation. Use before writing or changing a README, CONTRIBUTING.md, a page in docs/site, or decisions, plans and measurements in docs, and when adding, renaming or changing an option, setting, shortcut, exit status, message or output of a program.
user-invocable: false
---

# Documentation

## Where things go

The pages in `docs/site/` are for users, and are on [hemocyte.github.io](https://hemocyte.github.io).
Everything else is for people who work on the project, and stays on GitHub. The site links to it.

| File | Its job |
| --- | --- |
| `README.md` | The front page on GitHub |
| `CONTRIBUTING.md` | How to set up, change and test it, and where things are |
| `docs/decisions.md` | What we chose, and why |
| `docs/plan.md` | What isn't built yet |
| `docs/architecture.md` | How it works inside, if the code doesn't show that |
| `docs/measurements.md` | Numbers, and how we got them |
| `docs/releasing.md` | How a release is made |

Every repository has a README. Without a `CONTRIBUTING.md`, GitHub shows the one of `hemocyte/.github`, which
is enough for a small project. The other files exist when there's something to put in them. A project can have
special files too, such as `known-differences.toml` in a port. Say in `CONTRIBUTING.md` what they are.

Write each fact in one place and link to it. Only the example and the install steps are both in the README and
on the site.

- **README.** Logo, what it is, one example, link to the site, install, contributing, license, in this order.
- **Decisions.** Only what counts now, grouped by topic, each with its reason. A new decision replaces the old
  one, because Git has the history. Keep a rejected idea only if somebody is likely to suggest it again.
- **Plan.** The pull request that builds something takes it out of the plan. How to use it goes to the site,
  and the reasons go to `decisions.md`. Change the links to what you move, also in our other repositories.
  Moving a decision needs no question, but ask before you change what was decided.
- **Measurements.** Today's numbers are at the top, and the history is below. The site only has today's.

## Pages of the site

Programs that others can use have pages, also if they're an action too, such as Birgus. Other actions and test
repositories only have a README. The pages in `template` are the start for a new project. To add a project to
the site, follow [these
steps](https://github.com/hemocyte/.github/blob/main/docs/documentation.md#add-a-project).

[The README of the site](https://github.com/hemocyte/hemocyte.github.io#what-a-project-needs) has the format,
which CI checks. Read [references/pages.md](references/pages.md) for the names of the pages, the menu, and an
outline of each.

- A change to an option, a setting, a shortcut, an exit status or a message changes its page in the same pull
  request.
- A test compares each list of those with the program.
- Examples are real. Run the command and copy what it prints. If its output is always the same,
  `scripts/check` compares it with the page.
- If one of these tests is missing, say so in your report.
- The site shows the newest release, and only `speed` is from `main`. If a page is wrong or misleading, give the correction the title `fix:`,
  so that it gets released. Typos and better wording are `docs:` and wait for the next release.

## Words

Write for somebody who uses a terminal, but doesn't know the project, Blood, or the tool it's a port of. Many
readers don't have English as their first language. Pages about a library are for people who write Blood, but
don't know the library.

- Use short sentences, plain words and the present tense. The reader is "you".
- Give the answer or the command first, and the explanation after it.
- Explain a term the first time you use it, or link to its explanation. Then keep using the same word.
- Say what something does, and with which number if you have one. Leave out praise such as "powerful" or
  "blazing fast".
- Say early what doesn't work and what nobody has tested, on the first page or on "Install".
- Describe how things are, not what you changed. The changelog has the changes.
- Use American spelling, sentence case in headings, and no em dashes.
- Wrap Markdown at about 110 characters. Don't rewrap or respell text that you don't change otherwise.

Pictures are for programs with a window. A script takes them, so that they can be made again, and each has a
description for people who can't see it. Command line tools show their output as text.
