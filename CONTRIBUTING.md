# Contributing

Thanks for wanting to help out! Here's how it works.

## Before you start

- **Found a bug?** [Open an issue](../../issues/new/choose). The form asks for what I need to track it down.
- **Small fix?** Go ahead and open a PR.
- **Something bigger?** Open an issue first and tell me your plan. The code here is from the latest release, so I may already have changed the part you want to work on.
- **Just want to talk it over?** Come say hi on [Discord](https://discord.gg/zcEmHNqPjn).

## What I ask for

1. **One thing per PR.** A new feature and a bug fix should be two PRs. Small ones are much quicker for me to review.
2. **New extras are options, and off by default.** With everything off, the game should play like it does on the GameCube. Bug fixes don't need an option.
3. **Nothing from the game disc.** No textures, music, models, scripts, text or anything else that came off a disc, even if you've edited it. That goes for the files in your PR and anything you attach to it. Screenshots are fine.
4. **Only code you can share.** It should be your own, or under a license that works with MIT. Your PR goes out under this project's [license](LICENSE).

If you're making a mod, open an issue before you send it as a PR. I'm still working out the best home for mods.

## Making your change

1. Fork the repo and make a branch from `main`.
2. Build it with the steps in the [README](README.md#building-from-source).
3. Make your change. Game code fixes go in `src/`, not in `extern/`. If you need to change the renderer in `extern/aurora`, open a PR on [our aurora fork](https://github.com/itsendymion/aurora) too and link the two.
4. Play it! Try it with your option on and off, and tell me which devices you tested.
5. If you can, run the checks. They don't need a disc, but they do need clang and Rust:

   ```sh
   pip install libclang==18.1.1 numpy Pillow
   tools/checks.sh
   ```

   They don't run by themselves on a PR. If you can't get them going, say so and I'll run them.
6. Open your PR against `main`.

## What happens next

I do my day to day work in a private repo, and this one gets updated with each release. So I won't press Merge on your PR, but that doesn't mean it was turned down:

1. I review it here and test it.
2. Once it's ready, I bring it into my side.
3. It goes out with the next release. You're credited in the release notes and listed as a co-author on the commit, so it shows up on your GitHub profile too.
4. I close your PR with a link to the release it's in.

This is a spare time project, so it can take me a little while to get to things. Thanks for your patience, and for helping make the game better!
