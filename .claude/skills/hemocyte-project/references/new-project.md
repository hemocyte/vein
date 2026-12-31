# Start a new project

Wait for a yes after the research, the name, the plan and the logo. Until step 5, name the project in no
public issue, branch or pull request.

1. **Research.** Find out which programs do this already, what people miss in them, and whether Blood has
   what's needed. Try the riskiest part in a small test. Report it with a recommendation, also if that's not
   to build it.
2. **Name.** Suggest a few real animals that fit what the program does. Limulus, the horseshoe crab, has a
   shell and checks shell scripts. Check that no known program, package or GitHub project in the same field
   has the name. Don't make up names from "blood".
3. **Plan.** Write what it does, what it leaves out, its options and settings with examples, the license, and
   the steps to build it. Each step ends with something that can be tried. Start with "Decided", the list of
   what the maintainer has agreed to. The license is MIT, unless it's a port or uses code that requires
   another.
4. **Repository.** Follow "To add a repository" in the [README of
   hemocyte/.github](https://github.com/hemocyte/.github#settings), which starts from the template. Make it
   private, and stop after step 1 there, because `settings.toml` is public. The plan becomes `docs/plan.md`.
   The maintainer does the steps that need an owner, so give those as an exact list.
5. **Search it, then make it public.** Search all files and the whole history for secrets, private email
   addresses and paths, and for code of others that needs a notice. Report what you found, and go on with the
   steps there after a yes.
6. **Build.** One step of the plan at a time, in small pull requests. Each takes what it built out of the
   plan.
7. **Logo.** Make a few drafts in the style of the others, and let the maintainer choose. The project then has
   `docs/logo.svg`, and `docs/site/mark.svg` without a background.
8. **First release.** The pages of the site are ready before it. After it, try the install steps on a computer
   without the project. Then follow [Add a
   project](https://github.com/hemocyte/.github/blob/main/docs/documentation.md#add-a-project), and add it to
   `profile/README.md` in `hemocyte/.github`.
