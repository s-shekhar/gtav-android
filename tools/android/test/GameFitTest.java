// Host test for the setup screen's "does the game library still fit?" rule.
//   javac -d /tmp/gamefit_test tools/android/app/java/com/gtavrecomp/app/GameFit.java tools/android/test/GameFitTest.java
//   java -cp /tmp/gamefit_test com.gtavrecomp.app.GameFitTest
package com.gtavrecomp.app;

import java.util.Set;

public class GameFitTest {
    static int failures = 0;

    static void check(String what, GameFit.Fit expected, GameFit.Fit actual) {
        boolean ok = expected == actual;
        if (!ok) failures++;
        System.out.println((ok ? "ok   " : "FAIL ") + what + " -> " + actual + (ok ? "" : " (wanted " + expected + ")"));
    }

    public static void main(String[] args) {
        final String recipe = "recipeNEW";
        final Set<String> legacy = Set.of("shellV7", "shellV8", "shellV9");

        // The phone built the game with an app that recorded the shell hash, and this update only changed the shell.
        check("your phone: built by v7, updating to the fixed app", GameFit.Fit.LEGACY, GameFit.of(recipe, null, "shellV7", legacy));
        check("your phone: built by v9", GameFit.Fit.LEGACY, GameFit.of(recipe, null, "shellV9", legacy));
        // After the recipe is recorded once, any later shell-only update keeps the game.
        check("recipe recorded, same recipe (every later update)", GameFit.Fit.CURRENT, GameFit.of(recipe, recipe, null, legacy));
        check("recipe recorded, the shell hash no longer matters", GameFit.Fit.CURRENT, GameFit.of(recipe, recipe, "anythingElse", legacy));
        // What must still rebuild.
        check("recipe changed (new codegen inputs)", GameFit.Fit.REBUILD, GameFit.of(recipe, "recipeOLD", null, legacy));
        check("recipe changed, even with a legacy shell line", GameFit.Fit.REBUILD, GameFit.of(recipe, "recipeOLD", "shellV7", legacy));
        check("unknown shell hash (not one of ours)", GameFit.Fit.REBUILD, GameFit.of(recipe, null, "somebodyElse", legacy));
        check("empty info file", GameFit.Fit.REBUILD, GameFit.of(recipe, null, null, legacy));
        check("app without a recipe", GameFit.Fit.REBUILD, GameFit.of(null, recipe, null, legacy));

        System.out.println(failures == 0 ? "ALL PASSED" : failures + " FAILED");
        System.exit(failures == 0 ? 0 : 1);
    }
}
