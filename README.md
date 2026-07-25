# Project-7WondersAchitects
7 Wonders Architects C Implementation

# Key Features (Milestone 2)

# 1. Deck & Shuffling Engine
- *Fisher-Yates Shuffle*: Implements an O(n) unbiased randomization for the 120-card deck.
- *Stack Management*: Uses an array-based stack with 'pop', 'push', and 'peek' operations.

# 2. Game Mechanics
- *Card Selection*: A command-line interface allows players to choose from three different piles (Left, Right, or Central).
- *Side Effects*: Automatically processes cards upon draw
- *Resources*: Tracked for Wonder building.
- *Military*: Increments shields; "Horns" trigger global battles.
- *Science*: Logic to detect pairs or unique trios for Progress Tokens.

# 3. Wonder Construction
- Implements a check for "Same" vs "Different" resource requirements for each of the 5 Wonder stages.

# Unit Testing
The program includes a built-in test suite to verify the building blocks. 
To see the tests,we simply run the program; they execute before the main game loop.


# UI (Milestone 3)
A terminal-based implementation of the board game, developed in C.

# Milestone 3 Features
- *Library Used:* Standard C I/O with *ANSI Escape Codes*
- *Visual Interface:* - Custom ASCII Art title and welcome screen.
    - Side-by-side deck rendering with a hidden central deck.
    - Color-coded cards (Military: Red, Science: Green, Victory: Blue, Resources: Yellow).
    - Unicode support for Science symbols (🧭 Compass, 📜 Tablet, ⚙️ Gear).
- *Player Dashboard:* Detailed "Stash" view showing Wonder progress, resource counts, and military strength.


# The Cat Pawn Mechanism
- *Dynamic Ownership:* The Cat is a game element that moves between players when specific Victory cards (marked with 🐱) are drawn.
- *Enhanced Vision:* Implemented a conditional rendering system in the UI. If a player holds the Cat, the "Central Deck" (Deck 2) automatically reveals its top card inside the box, replacing the "HIDDEN" artwork.
- *Scoring Integration:* The final scoreboard logic now awards a +2 VP "Cat Bonus" to the player holding the pawn at the end of the game.


# Military: Shields vs. Horns
- I implemented a dual-state military system to separate long-term defense from aggressive mobilization:

- *Permanent Shields*: Acquired from standard cards; these remain for the entire game to provide a defensive baseline.

- *Temporary Shields (Horns):* Acquired from "Horn" cards; these provide a power boost for the immediate next battle only and are discarded afterward.

- *Conflict Trigger:* Each Horn drawn flips a global conflict token. Once the limit (3) is reached, a battle is triggered immediately across the entire table.


# The Gold Mechanic (Wildcard)
- Gold is treated as a universal resource rather than a standard material:

- *Wildcard Logic:* In canBuildStage(), Gold acts as a "fill" resource. It can complete a set of the "Same" resources or act as a unique "Different" resource.

- *Priority Spending:* The engine is programmed to consume standard resources first, preserving Gold wildcards for future, more difficult Wonder stages.

- AI Valuation: Because Gold reduces the risk of "dead turns," all AI agents are tuned to prioritize Gold over any single standard resource.


# Game Flow & Completion

- The game loop was refined to ensure equal turn distribution. Instead of ending instantly when a Wonder is finished, the game allows the current round to complete.

- *Trigger:* A player reaches the final Wonder stage.

- *Resolution:* The loop finishes the remaining players' turns so everyone has played an equal number of rounds.


# Official Tie-Breaker Scoring

- To move beyond simple point totals, I implemented the official 7 Wonders Architects tie-breaking logic:

- *Primary:* Total Victory Points (Wonder stages + Blue cards + Military tokens + Progress tokens + Cat).

- *Tie-Breaker:* The Finish Rank. If two players have the same score, the player who reached the highest Wonder stage first (stored via finish_rank) is declared the winner.


# Integration Testing

- A dedicated runIntegrationTest() suite was added to verify the "handshake" between different game systems:

- *Military-to-Battle:* Confirmed that drawing horns correctly triggers resolveMilitaryConflict.

- *Science-to-Token:* Validated that gathering specific symbol sets automatically awards the +4 VP Progress Tokens.

- *Resource-to-Build:* Tested the logic of using standard resources combined with Gold wildcards to advance Wonder stages.


# Heuristic AI Agents (Milestone 5-6)
- The game features three distinct autonomous agents designed to simulate different strategic "personalities" found in human playstyles:

- *The Greedy Builder:* Operates on a "Wonder-First" policy. It prioritizes Gold and specific missing resources. It treats the game as a race to trigger the end condition.

- *The Warlord:* A high-aggression agent. It prioritizes Red cards (especially Horns) to ensure it wins every conflict, effectively farming Military Victory tokens to outpace builders.

- *The Balanced Strategist:* The most complex agent. It focuses on Science sets in the early game to gain permanent buffs/points and pivots to high-value Victory cards in the late game.

# Action Value Analysis
- To develop these agents, we performed a mathematical analysis of the game's economy to determine the average *Victory Points (VP) per Turn*:

| Action | Avg. VP Value | Strategic Note |
| :--- | :--- | :--- |
| **Wonder Stage** | ~3.5 VP | High impact; provides the primary path to victory. |
| **Military Win** | 3.0 - 6.0 VP | High variance; only valuable if you have the most shields. |
| **Science Pair** | 2.0 VP | Consistent; Science tokens are "safe" points. |
| **Blue Card** | 3.0 VP | The "floor" value; best when no resources help the Wonder. |
| **The Cat** | 5.0+ VP | Highest value card (2 VP + tactical peeking advantage). |


# Project Dependencies & Architecture (Weeks 13-14)

# Project Dependencies
- To compile and execute this application, ensure your environment meets the following baseline criteria:  
    - Language Standard: C99 or later.
    - Compiler: gcc (GNU Compiler Collection) or any compatible C compiler.
    - Libraries: Uses exclusively native Standard C Libraries (stdio.h, stdlib.h, string.h, time.h, stdbool.h).
    - Cross-Platform Compatibility Headers: Windows Systems: Dynamically includes <windows.h> to handle console environmental clearing (cls) and execution delays (Sleep).  
        - POSIX Systems (Linux/macOS): Dynamically includes <unistd.h> for terminal cleanup commands (clear) and precision microseconds delays (usleep).


# Core Architecture & Components
- The software is engineered around a centralized state machine driven by three structural tiers:  

# 1. Architectural Layout
- Global Configuration Maps: Fixed macro constraints define layout sizing definitions including a maximum of 7 concurrent players (MAX_PLAYERS) and a strict 120-card structural layout allocation cap (MAX_CARDS).
- Central Game Engine Block (Game Structure): Acts as the centralized truth ledger. It orchestrates active loop cycles, holds player array memory stacks, aggregates global conflict counters (conflict_tokens_flipped), and maps unique variable state parameters like active Cat possession markers (cat_owner_id).  
- Entity Registers (Player Structure): Holds unique status allocations for every player entry, mapping physical resource vector indexes, separate tracked shield power classifications, current construction status trackers, and specific tournament progression timestamps (finish_rank).  

# 2. Functional Subsystems
- Deterministic Card Stack Layer: Regulates stack integrity using dedicated vector array manipulation points. Data queries execute via strict LIFO validation routines (popCard, pushCard, and peekCard).  
- Rule Engine Integrations: Operates as a series of standalone mathematical checks. The building pipeline (buildWonderStage) checks item states against dynamic wildcards. The combat resolver (resolveMilitaryConflict) processes point updates down adjacent array spaces to evaluate immediate left and right neighbor constraints.  

# 3. Dynamic Match Setup Configuration
- Player Scale Entry: Provide an integer value from 2 to 7 when prompted for your desired player count.

- Profile Strategy Allocation: For each individual slot, define the structural configuration entry manually:

    Enter 0 to launch an interactive human player instance.

    Enter 1 to spawn a Greedy Builder bot profile.

    Enter 2 to spawn a Warlord bot profile.

    Enter 3 to spawn a Balanced Strategist bot profile.

# 4. Direct Manual Simulation Interruption (Exit Strategy)
- Human Player Interception: Type 0 and hit Enter during any card collection phase to immediately abandon the match layout.

- Automated AI Simulation Bypass: To prevent automated loops from spinning indefinitely when checking bot match histories, a customized diagnostic interrupt catch is built directly into the turn sequence loop. Type q, Q, or 0 and press Enter during any turn delay transition window. The engine will instantly break the main execution loop, gracefully shut down the match layout, and proceed straight to final tie-breaker tally reports.


# Empirical Performance Testing (3 Self-Games)
To satisfy the evaluation requirements, three complete simulation matches were run locally using the custom manual-interrupt diagnostic debug system.

| Match ID | Player Mix | Winner | Key Strategic Observation |
| :--- | :--- | :--- | :--- |
| **Game 1** | 1 Human, 2 Balanced AIs | **Balanced AI (P3)** | The human player focused heavily on military, but the Balanced AI secured two consecutive Science tokens early on, generating an uncatchable victory point engine. |
| **Game 2** | 3 AI Agents (All Archetypes) | **Greedy Builder** | In a low-player count setup (3 players), the Greedy Builder completed all 5 Wonder stages at high velocity, leaving no time for the Warlord to farm battle points. |
| **Game 3** | 1 Human, 3 Warlords | **Human Player** | The three Warlord AIs over-saturated the table with military power. Because shields were universally high, battles yielded low point spreads, allowing the human to win via passive blue cards. |

---

# Classmate Peer-Testing Results
The engine binaries were compiled and rigorously tested against two classmates to evaluate agent resilience against non-deterministic human strategies:

- *Test Case 1 (Vs. Classmate A):* The classmate attempted an aggressive military approach. The updated `Warlord` agent matched shield counts perfectly and correctly snatched up temporary shield cards right before global conflicts triggered, neutralizing the human player's primary points source.
- *Test Case 2 (Vs. Classmate B):* The classmate played a slow, distributed engine strategy. The `Greedy Builder` exploited this by rushing construction stages with optimized Gold wildcard spending, triggering the game-ending condition by turn 14 and winning on pacing.

---

# Heuristic Policy Improvement Proposal
Analysis of automated and human match behaviors outlines distinct opportunities for future policy optimization updates:

*   **⚡ Dynamic Archetype Phase Swapping:** 
    Agents are currently hard-locked into a single decision tree framework from start to finish. Upgrading this logic to support dynamic state scaling would allow a `Warlord` agent to temporarily drop military priority weights and pivot to scoring Blue cards if it detects its local neighbors have completely stopped drafting shield options.
*   **🐱 Advanced Multi-Turn Cat Inversions:** 
    The Cat pawn's deck preview feature is under-leveraged by current heuristic algorithms. An improved policy profile would allow the `Balanced Strategist` to cross-reference a peeked center card against its current inventory arrays. If a hidden card completes an active science pair, the agent should value Deck 2 at an inflated +4 VP weight, smartly overwriting default sidedeck preferences.
