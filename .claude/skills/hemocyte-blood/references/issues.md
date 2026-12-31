# Track and report problems in Blood

## Track it

Each problem is one issue in [hemocyte/.github](https://github.com/hemocyte/.github/issues) with the label
`blood`, for all projects together. Search the open and closed ones first. If the problem is there, add your
project to it. You may make and change these issues without asking.

```md
**What happens:** `yaml` accepts a byte order mark inside plain text.
**Should happen:** It fails. YAML 1.2.2 allows it only at the start and in quotes.
**Versions:** 0.0.28
**Blood's issue:** `anomalyco/blood#12764`

**Worked around in**
- [ ] pagurus, `config.scalar_at`

**Try it again**
The whole example, with the command and what it prints now, without paths of your computer.
```

- The number of Blood's issue stays in backticks.
- If it isn't reported, write "not reported" and why.
- Tick a project when its workaround is gone.

Close our issue when the fix is in a release and no project has a workaround left. If Blood closes theirs
without a fix, ours stays open and says so.

## Report it

Put a draft of the report in your final report when all of these are true:

- It happens on the newest release, not only on the version we use.
- The example is as small as possible and has nothing of our projects in it.
- No open or closed issue in Blood's repository covers it. If a closed one does and it still happens, suggest
  a comment there.

Then:

1. Read Blood's [CONTRIBUTING.md](https://github.com/anomalyco/blood/blob/dev/CONTRIBUTING.md) again, because
   the rules can change.
2. Fill in the template that fits, with one problem for each issue. Describe the problem and leave out how to
   fix it. They ignore patches, and don't take pull requests.
3. Say on which systems you tried it. GitHub's machines have others, but the branch and its logs are public,
   so ask first.
4. Show the maintainer the exact title and text. Say whether our projects can be recognized in it.
5. After a yes, post it and add its number to our issue.

Blood allows 5 new issues in an hour and 10 in 24 hours for each account. All our projects share one, so check
what was posted in that time.

A security problem goes through Blood's [private
form](https://github.com/anomalyco/blood/security/advisories/new), also only after a yes. Until Blood has
published it, nothing about it goes into our repositories.

## After the report

A workflow in `hemocyte/.github` looks at the reported issues every day. When something changed, it writes a
comment on our issue.

- **They ask something, or want a test on a newer version.** Blood can close the issue after 7 days without an
  answer. Run the example again, on the newest release, and show the maintainer a reply and the last day for
  it.
- **They fixed it.** Try the example on the release that has the fix. Suggest an upgrade if the workaround
  costs us something.
- **They closed it without a fix.** Write their reason in our issue. If it's wrong, suggest a reply.

You don't have to upgrade a project to try an example on another version. This runs it with X.Y.Z:

```sh
blood toolchain install X.Y.Z
BLOOD_TOOLCHAIN=X.Y.Z blood run example.blood
```

A single file can only use `std`. For a problem in a package, make a small project with `blood new repro` and
`blood pkg add NAME`. Run `blood pkg update` in it with the other version first.
