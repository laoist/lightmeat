# A stored film is its name

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

When the meter stores which film a camera has loaded, it stores the film's name: "Fomapan 400", or "Custom 2". On waking, `lib/films` finds the film of that name. We chose this because the list of built-in films grows by pull request, and whatever identifies a stored film has to mean the same film after the list has changed.

The first version stored the film's place in the list. Adding a film moved the places, the stored block still passed its check, and a camera woke with a different film loaded and the rated ISO of the old one.

## Considered Options

- **The place in the list, with a rule that new films only go at the end.** The smallest change, but the knob goes through films in the list's order, so the order could never be tidied, and the rule would be only as good as the test that enforced it.
- **A fixed number for each film, never reused.** Smaller in the stored block, and it would survive a film being renamed. But every new film would need the next unused number, a contributor could reuse or change one, and a list of the numbers given out would have to be kept outside the code for a test to check them against.
- **The name (chosen).** There is nothing to assign and nothing to guard: a contributor adding a film cannot break it. The name is what the screen already shows.

## Consequences

A film's name is not changed once it has shipped. A meter that had that film loaded would no longer find it, and would treat the camera as if the first film had just been loaded.

The list is free to be in any order, so it is alphabetical, with the custom films last, and a new film goes in its alphabetical place. A new meter starts with whichever film is first, so a film that sorts before the first one changes what a new meter shows.

Every name has to be unique and fit the room the stored block gives it, which is 11 characters. A test checks both. The stored block is about 50 bytes larger than it would be with numbers.
