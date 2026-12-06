package com.gtavrecomp.app;

import java.util.Set;

/**
 * Whether the game library built on this phone still fits the app (no Android types, so it is tested on the host:
 * tools/android/test/GameFitTest.java).
 *
 * The library is made from a "recipe" (assets/recipe.txt, tools/android/make_kit.sh): the function list, the
 * partition, the freestanding sources, the hook and export lists and the compiler headers. A shell
 * (libgtav_fast.so) that keeps the hook list works with any library made from the same recipe, so only a changed
 * recipe asks for a new build. Apps before this recorded the hash of their libgtav_fast.so instead ("shell" in
 * game.txt); every one of them is listed in assets/legacy_shells.txt and has this recipe's hooks.
 */
final class GameFit {
    enum Fit {
        /** Built from this app's recipe. */
        CURRENT,
        /** Built by an earlier app that recorded a shell hash; fits, and the recipe should be recorded now. */
        LEGACY,
        /** Built from another recipe, or from something unknown: build the game again. */
        REBUILD,
    }

    private GameFit() {}

    /**
     * @param appRecipe     this app's recipe
     * @param builtRecipe   the recipe the library on the phone records, or null
     * @param builtShell    the shell hash it records instead (older apps), or null
     * @param legacyShells  the shell hashes of the older apps whose libraries fit
     */
    static Fit of(String appRecipe, String builtRecipe, String builtShell, Set<String> legacyShells) {
        if (appRecipe == null) return Fit.REBUILD;
        if (appRecipe.equals(builtRecipe)) return Fit.CURRENT;
        if (builtRecipe == null && builtShell != null && legacyShells.contains(builtShell)) return Fit.LEGACY;
        return Fit.REBUILD;
    }
}
