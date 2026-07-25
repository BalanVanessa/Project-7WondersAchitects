#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#ifdef _WIN32
    #include <windows.h> // For Sleep()
#else
    #include <unistd.h>  // For usleep()
#endif

const char* TYPE_NAMES[] = {"Resource", "Military", "Science", "Victory", "Cat"};

#define MAX_PLAYERS 7
#define MAX_CARDS 120
#define MAX_STAGES 5
#define MAX_PROGRESS_TOKENS 10
#define TOTAL_CONFLICT_TOKENS 3 // Common for 2-3 players

#define RED   "\x1B[31m"
#define GRN   "\x1B[32m"
#define YEL   "\x1B[33m"
#define BLU   "\x1B[34m"
#define MAG "\x1B[35m"
#define CYN "\x1B[36m"
#define RESET "\x1B[0m"

void clearScreen() {
    #ifdef _WIN32
        system("cls");
    #else
        system("clear");
    #endif
}

/*
    Card types available
    Each card type produces a different effect.
*/
typedef enum {
    RESOURCE,
    MILITARY,
    SCIENCE,
    VICTORY,
    CAT
}CardType;


typedef enum{
    GEAR,
    COMPASS,
    TABLET,
    NONE_SCI
}ScienceSymbol;


typedef enum {
    STONE,    // 0
    WOOD,     // 1
    CLAY,     // 2
    PAPYRUS,  // 3
    GLASS,    // 4
    GOLD      // 5
} ResourceType;


typedef enum { 
    ARCHITECTURE,
    ECONOMY,
    TACTICS, 
    URBANISM 
}ProgressTokenType;

/*
    Structure representing a card.
    id -> unique identifier
    type -> category of the card
    value -> effect strength (points, shields, etc.)
*/
typedef struct {
    int id;
    CardType type;
    ResourceType resource;
    int shields; 
    int horns;   // 1 or 2 horns trigger battle
    ScienceSymbol science_symbol;
    int vp;
    int has_cat;
}Card;


/*
    Deck structure used for left, right, and center piles.
*/
typedef struct {
    Card cards[MAX_CARDS];
    int top;
} Deck;


/*
    Structure representing a Wonder stage.
    required_resources -> how many resources are needed
    built -> indicates if the stage is completed
*/
typedef struct {
    int req_count;
    int must_be_diff; // 1 = Different resources, 0 = Same resources
    int vp;
    int built;
} WonderStage;

 typedef enum {
    SETUP,
    PLAYING,
    GAME_OVER
} GameState; 

/*
    Structure representing a player.
*/
typedef struct {
    int id;
    int resources[6]; 
    int gold;
    int shields;
    int total_vp;
    int science_counts[3]; 
    int progress_tokens_count;
    WonderStage stages[MAX_STAGES];
    int current_stage;
    int military_victory_tokens;
    int has_cat;
    int permanent_shields; // From Wonders or certain Progress Tokens
    int temporary_shields; // From Red Cards (Military)
    int finish_rank; // 0 if not finished, 1 for first to finish, 2 for second, etc.
} Player;


/*
    Main game structure containing the full game state.
*/
typedef struct {
    Player players[MAX_PLAYERS];
    int num_players;
    Deck central_deck;
    Deck table_piles[MAX_PLAYERS]; 
    int current_player;
    int conflict_tokens_flipped; 
    GameState state;
    int cat_owner_id;
} Game;

// --- Progress Token Logic ---

const char* getResourceName(int id) {
    const char* names[] = {"Stone", "Wood", "Clay", "Papyrus", "Glass", "Gold"};
    if (id >= 0 && id <= 5) return names[id];
    return "?????";
}

void grantProgressToken(Player *p) {
    p->progress_tokens_count++;
    p->total_vp += 4; // Simplified: Each token is worth 4 points
    printf(" -> [SCIENCE] Player %d gained a Progress Token! (+4 VP)\n", p->id+1);
}

void handleScienceCard(Player *p, Card c) {
    p->science_counts[c.science_symbol]++;
    
    // Rule: 2 identical symbols = 1 Token
    if (p->science_counts[c.science_symbol] >= 2) {
        p->science_counts[c.science_symbol] -= 2;
        grantProgressToken(p);
    }
    
    // Rule: 3 different symbols = 1 Token
    if (p->science_counts[GEAR] > 0 && p->science_counts[COMPASS] > 0 && p->science_counts[TABLET] > 0) {
        p->science_counts[GEAR]--;
        p->science_counts[COMPASS]--;
        p->science_counts[TABLET]--;
        grantProgressToken(p);
    }
}

const char* getCardIcon(Card c) {
    if (c.id == -1) return "      ";
    if (c.type == RESOURCE) {
        switch(c.resource) {
            case 0: return "[🪨  STON]"; // Stone
            case 1: return "[🪵  WOOD]"; // Wood
            case 2: return "[🧱  CLAY]"; // Clay
            case 3: return "[📜  PAPY]"; // Papyrus
            case 4: return "[🧪  GLAS]"; // Glass
            case 5: return "[⭐  GOLD]"; // Gold
            default: return "[📦  RESO]";
        }
    } else if (c.type == MILITARY) {
        if (c.horns > 0) {
            return "[⚠️ 🛡️  TEMP]"; // Temporary shield icon string
        } else {
            return "[🔒🛡️  PERM]"; // Permanent shield icon string
        }
    } else if (c.type == SCIENCE) {
        switch(c.science_symbol) {
            case GEAR:    return "[⚙️  GEAR]";
            case COMPASS: return "[🧭  COMP]";
            case TABLET:  return "[📖  TOME]";
            default:      return "[🧪  SCIE]"; 
        }
    } else if (c.type == VICTORY) {
        return c.has_cat ? "[🐱  CAT ]" : "[🏆  VICT]";
    }
    return "      ";
}

// --- Military & Building Logic ---

void resolveMilitaryConflict(Game *game) {
    printf("\n*** BATTLE COMMENCES! Comparing Shields... ***\n");


    for (int i = 0; i < game->num_players; i++) {
        int left = (i - 1 + game->num_players) % game->num_players;
        int right = (i + 1) % game->num_players;
        
        int wins = 0;
        if (game->players[i].shields > game->players[left].shields) wins++;
        if (game->players[i].shields > game->players[right].shields) wins++;
        
        game->players[i].military_victory_tokens += (wins * 3);
        printf(" Player %d won %d battles (+%d points)\n", i+1, wins, wins * 3);
    }

    // Reset temporary shields and conflict tokens
    for (int i = 0; i < game->num_players; i++) game->players[i].temporary_shields = 0; 
    game->conflict_tokens_flipped = 0;
    printf("**********************************************\n\n");
}

void handleMilitaryCard(Game *game, Player *p, Card c) {
    p->shields += c.shields;
    if (c.horns > 0) {
        game->conflict_tokens_flipped += c.horns;
        printf(" (Horns flipped: %d/%d)\n", game->conflict_tokens_flipped, TOTAL_CONFLICT_TOKENS);
        if (game->conflict_tokens_flipped >= TOTAL_CONFLICT_TOKENS) {
            resolveMilitaryConflict(game);
        }
    }
}

Card generateRandomCard() {
    Card c;
    c.id = rand() % 1000;
    int r = rand() % 100;
    if (r < 40) { 
        c.type = RESOURCE; 
        c.resource = rand() % 6;
    } else if (r < 70) { 
        c.type = MILITARY; 
        c.shields = (rand() % 2) + 1; 
        c.horns = (rand() % 3 == 0) ? 1 : 0; 
    } else if (r < 85) { 
        c.type = SCIENCE; 
        c.science_symbol = rand() % 3;
    } else { 
        c.type = VICTORY; 
        c.vp = 3; 
    }
    return c;
}

//We use the Fisher-Yates method to randomize the deck of cards
void shuffle(Deck *deck) {
    if (deck->top <= 0) return;
    
    for (int i = deck->top - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        // Swap cards[i] with cards[j]
        Card temp = deck->cards[i];
        deck->cards[i] = deck->cards[j];
        deck->cards[j] = temp;
    }
}

void pushCard(Deck *deck, Card card) {
    if (deck->top < MAX_CARDS) {
        deck->cards[deck->top++] = card;
    }
}

Card popCard(Deck *stack) {
    if (stack->top <= 0) {
        Card empty = {-1, RESOURCE, 0, 0, 0, NONE_SCI, 0};
        return empty;
    }
    
    // Decrement top FIRST, then return that card
    stack->top--;
    return stack->cards[stack->top];
}

Card peekCard(Deck *stack) {
    Card empty = {-1, RESOURCE, 0, 0, 0, NONE_SCI, 0};

    // Check if the deck has any cards
    if (stack->top <= 0) {
        return empty; 
    }

    // Return the card at 'top - 1' but DO NOT decrement top
    return stack->cards[stack->top - 1];
}

void fillDeck(Deck *deck) {
    deck->top = 0;
    int victoryCount = 0;
    // Fill with a mix of 120 cards
    for (int i = 0; i < 120; i++) {
        Card c;
        c.id = i;
        c.has_cat = 0;
        if (i < 50) {
            c.type = RESOURCE;
            c.resource = rand() % 6;
        } else if (i < 90) {
            c.type = MILITARY;
            c.shields = (rand() % 2) + 1;
            c.horns = (i % 5 == 0) ? 1 : 0; // 20% of military have horns
        } else if (i < 110) {
            c.type = SCIENCE;
            c.science_symbol = rand() % 3;
        } else {
            c.type = VICTORY;
            c.vp = 3;
            if (victoryCount % 3 == 0) {
                c.has_cat = 1;
            }
            victoryCount++;
        }
        deck->cards[deck->top++] = c;
    }
    shuffle(deck);
}

void initPlayer(Player *p, int id) {
    memset(p, 0, sizeof(Player));
    p->id = id;
    for (int i = 0; i < MAX_STAGES; i++) {
        p->stages[i].req_count = 2 + (i / 2); // Simplified rule
        p->stages[i].must_be_diff = i % 2;
        p->stages[i].vp = 3 + i;
        p->stages[i].built = 0;
    }
}

void createInitialDecks(Game *game) {
    for (int i = 0; i < 100; i++) {
        pushCard(&game->central_deck, generateRandomCard());
    }
    shuffle(&game->central_deck);

    for (int i = 0; i < game->num_players; i++) {
        for (int j = 0; j < 10; j++) {
            pushCard(&game->table_piles[i], generateRandomCard());
        }
    }
}


void initGame(Game *game, int num_players) {
    game->num_players = num_players;
    game->current_player = 0;
    game->conflict_tokens_flipped = 0;
    game->state = PLAYING;
    
    for (int i = 0; i < num_players; i++) {
        initPlayer(&game->players[i], i);
        game->table_piles[i].top = 0;
    }
    game->central_deck.top = 0;
    createInitialDecks(game);
}


void applyCardEffect(Player *player, Card card) {
    switch (card.type) {
        case RESOURCE: 
            if (card.resource == 5) { // Index 5 is GOLD
                player->gold++;
            } else if (card.resource >= 0 && card.resource <= 4) {
                // Indices 0, 1, 2, 3, 4 are Stone, Wood, Clay, Papyrus, Glass
                player->resources[card.resource]++; 
            }
            break;
        case MILITARY: 
            if (card.horns > 0) player->temporary_shields += card.shields;
            else player->permanent_shields += card.shields;
            player->shields = player->permanent_shields + player->temporary_shields;
            break;
        case SCIENCE:  
            handleScienceCard(player, card); 
            break;
        case VICTORY:  
            player->total_vp += card.vp; 
            if (card.has_cat) player->has_cat = 1; // Logic for the cat
            break;
        case CAT:
            // The Cat's "Ownership" is handled in the main loop
            break;
        default:
            break;
    }
}


int canBuildStage(Player *p) {
    if (p->current_stage >= MAX_STAGES) return 0;
    WonderStage s = p->stages[p->current_stage];
    
    if (s.must_be_diff) {
        int distinct_res = 0;
        for (int i = 0; i < 5; i++) { 
            if (p->resources[i] > 0) distinct_res++;
        }
        return (distinct_res + p->gold >= s.req_count);
    } else {
        // Must be Same: We check if any one resource + gold reaches the count
        for(int i = 0; i < 5; i++) {
            if(p->resources[i] + p->gold >= s.req_count) return 1;
        }
    }
    return 0;
}

void buildWonderStage(Player *p, Game *game) {
    if (!canBuildStage(p)) return;
    WonderStage *s = &p->stages[p->current_stage];
    
    if (s->must_be_diff) {
        int distinct_used = 0;
        for(int i = 0; i < 5; i++) {
            if(p->resources[i] > 0) {
                p->resources[i]--; 
                distinct_used++;
                if(distinct_used == s->req_count) break;
            }
        }
        // We use Gold for the remainder
        while(distinct_used < s->req_count && p->gold > 0) {
            p->gold--;
            distinct_used++;
        }
    } else {
        // "Same" resources requirement
        for(int i = 0; i < 5; i++) {
            // We find the FIRST resource type that can complete the stage with Gold
            if (p->resources[i] + p->gold >= s->req_count) {
                int needed = s->req_count;
                
                // We use all available of this one type (up to what is needed)
                int from_res = (p->resources[i] >= needed) ? needed : p->resources[i];
                p->resources[i] -= from_res;
                needed -= from_res;
                
                // We take the absolute remainder from Gold
                p->gold -= needed; 
                break;
            }
        }
    }
    s->built = 1;
    p->current_stage++;

    // MILESTONE 5: Set the Finish Rank
    if (p->current_stage >= MAX_STAGES) {
        int finishers = 0;
        for (int i = 0; i < game->num_players; i++) {
            if (game->players[i].finish_rank > 0) finishers++;
        }
        p->finish_rank = finishers + 1; // First person gets 1, second gets 2
    }
}

int checkGameEnd(Game *game) {
    for (int i = 0; i < game->num_players; i++) {
        if (game->players[i].current_stage >= MAX_STAGES) {
            return 1;
        }
    }
    return 0;
}

void nextTurn(Game *game) {
    game->current_player = (game->current_player + 1) % game->num_players;
}

int calculateScore(Player *p) {
    int score = p->total_vp;
    for (int i = 0; i < MAX_STAGES; i++) {
        if (p->stages[i].built) score += p->stages[i].vp;
    }
    return score;
}

void printPlayerStatus(Player *p,int cat_owner_id) {
    printf("\n--- STATUS: Player %d ---\n", p->id + 1);
    printf("Wonder: [");
    for(int i = 0; i < MAX_STAGES; i++) {
        printf(p->stages[i].built ? GRN "X" RESET : "_");
    }
    printf("] (Stage %d/%d)\n", p->current_stage, MAX_STAGES);
    
    printf(YEL "Resources: ");
    const char* resNames[] = {"Stone", "Wood", "Clay", "Papy", "Glas"};
    for (int i = 0; i < 5; i++) {
        printf("%s: %d | ", resNames[i], p->resources[i]);
    }
    printf(YEL "\n  ⭐ GOLD: %d (Can be used as any resource)\n" RESET, p->gold);

    printf(RED "MILITARY POWER: %d  Total\n", p->permanent_shields + p->temporary_shields);
    printf("  ├─ Permanent: %d 🛡️\n", p->permanent_shields);
    printf("  └─ Temporary: %d 🎺 (Will vanish after battle)\n" RESET, p->temporary_shields);

    printf(GRN "Science: ⚙️ :%d  🧭:%d  📜:%d\n" RESET, 
           p->science_counts[0], p->science_counts[1], p->science_counts[2]);
    
    printf("Progress: %-2d | " BLU "Prestige: %d ★\n" RESET, 
           p->progress_tokens_count, p->total_vp);
    if (p->id == cat_owner_id) {
        printf(YEL "╔═══════════════════════╗\n");
        printf("║  🐱 CAT REVEAL ACTIVE ║\n");
        printf("╚═══════════════════════╝\n" RESET);
    }
    printf("--------------------------------------------\n");
}

// Helper function to describe the card
void printCardShort(Card c) {
    if (c.id == -1) {
        printf("EMPTY");
        return;
    }
    
    switch(c.type) {
        case RESOURCE: 
            printf(YEL "%s" RESET, getResourceName(c.resource)); 
            break;
        case MILITARY: 
            printf(RED "Military 🛡️ (%d Shld%s)" RESET, c.shields, c.horns ? " + Horn 📢" : ""); 
            break;
        case SCIENCE:  
            if (c.science_symbol == GEAR)         printf(GRN "Science (Gear ⚙️ )" RESET);
            else if (c.science_symbol == COMPASS) printf(GRN "Science (Compass 🧭 )" RESET);
            else if (c.science_symbol == TABLET)  printf(GRN "Science (Tablet 📜 )" RESET);
            else                                  printf(GRN "Science (Unknown)" RESET);
            break;
        case VICTORY:  
            printf(BLU "Victory Card (%d VP)%s" RESET, c.vp, c.has_cat ? " 🐱" : "");
            break;
        default:
            printf("Special Card");
            break;
    }
}


void printColoredCardName(Card c) {
    if (c.id == -1) {
        printf("%-14s", "EMPTY");
        return;
    }
    
    switch(c.type) {
        case RESOURCE: printf(YEL "%-14s" RESET, "RESOURCE"); break;
        case MILITARY: printf(RED "%-14s" RESET, "MILITARY"); break;
        case SCIENCE:  printf(GRN "%-14s" RESET, "SCIENCE");  break;
        case VICTORY:  printf(BLU "%-14s" RESET, "VICTORY");  break;
        default:       printf("%-14s", "UNKNOWN"); break;
    }
}

void renderDecks(Card left, Card mid, Card right, int showMid) {
    printf(CYN "      [DECK 1]           [DECK 2]           [DECK 3]" RESET "\n");
    printf("  ________________   ________________   ________________\n");
    
    printf(" | %-14s   | | ", getCardIcon(left));
    
    if (showMid) {
        printf("%-14s", getCardIcon(mid));
    } else {
        printf("       " MAG "/\\" RESET "    ");
    }
    
    printf("  | | %-14s   |\n", getCardIcon(right));

    printf(" | "); printColoredCardName(left); printf(" | | ");
    
    if (showMid) {
        printColoredCardName(mid);
    } else {
        printf("  " MAG "  HIDDEN    " RESET " ");
    }
    
    printf("| | "); printColoredCardName(right); printf(" |\n");

    printf(" |________________| |________________| |________________|\n");
}

void printTitle() {
    clearScreen();
    printf(CYN);

    printf("  ______      __          __              _               _       \n");
    printf(" |____  |     \\ \\        / /             | |             | |      \n");
    printf("     / /       \\ \\  /\\  / /__  _ __    __| | ___ _ __ ___| |      \n");
    printf("    / /         \\ \\/  \\/ / _ \\| '_ \\  / _` |/ _ \\ '__/ __| |      \n");
    printf("   / /           \\  /\\  / (_) | | | || (_| |  __/ |  \\__ \\_|      \n");
    printf("  /_/             \\/  \\/ \\___/|_| |_| \\__,_|\\___|_|  |___(_)      \n");
    printf(YEL "\n               --- A R C H I T E C T S ---" RESET "\n\n");

    printf("           " YEL "/\\" RESET "                   " YEL "  /\\" RESET "\n");
    printf("          " YEL "/  \\" RESET "       _____       " YEL "/  \\" RESET "\n");
    printf("         " YEL "/____\\" RESET "     |     |     " YEL "/____\\" RESET "\n");
    printf("        |      |    |  " GRN "+" RESET "  |    |      |\n");
    printf("  " CYN "______|______|____|_____|____|______|______" RESET "\n\n");
}

void waitForEnter() {
    printf("\n" CYN " Press [Enter] to continue ..." RESET);
    int c;
    while ((c = getchar()) != '\n' && c != EOF); 
}

void runIntegrationTest(Game *game) {
    printf(MAG "\n--- STARTING MILESTONE 4 INTEGRATION TEST ---\n" RESET);
    Player *p1 = &game->players[0];
    Player *p2 = &game->players[1];
    
    // Reset players for a clean test state
    initPlayer(p1, 0);
    initPlayer(p2, 1);

    // 1. TEST: Military Conflict Integration
    printf("Testing Military Conflict...");
    p1->military_victory_tokens = 3; // Player 1 has 3 shields
    game->conflict_tokens_flipped = 3; // Force a battle
    resolveMilitaryConflict(game); // This should trigger the battle logic
    if (p1->military_victory_tokens > 0) 
        printf(GRN " [PASS]" RESET " Battle triggered, tokens awarded.\n");
    else 
        printf(RED " [FAIL]" RESET " Battle did not trigger!\n");

    // 2. TEST: Science Token Integration
    printf("Testing Science Progress...");
    Card sci1 = {10, SCIENCE, 0, 0, 0, 0, 0};
    Card sci2 = {11, SCIENCE, 0, 0, 0, 0, 0};
    applyCardEffect(p1, sci1);
    applyCardEffect(p1, sci2); // Player 1 now has a pair of "Law"
    if (p1->progress_tokens_count > 0)
        printf(GRN " [PASS]" RESET " Science pair converted to Progress Token.\n");
    else 
        printf(RED " [FAIL]" RESET " Science pair ignored!\n");

    // 3. TEST: Wonder Progression Integration
    printf("Testing Wonder Build Chain...");
    // Give p2 enough for Stage 0 (2 Same)
    p2->resources[WOOD] = 2;
    buildWonderStage(p2,game);
    // Give p2 enough for Stage 1 (2 Different) using Gold
    p2->resources[STONE] = 1;
    p2->gold = 1;
    buildWonderStage(p2,game);

    if (p2->current_stage == 2) 
        printf(GRN " [PASS]" RESET " Wonder advanced from Stage 0 to 2 using Wildcards.\n");
    else 
        printf(RED " [FAIL]" RESET " Wonder stuck at Stage %d\n", p2->current_stage);


    printf(MAG "--- INTEGRATION TESTS COMPLETE ---\n\n" RESET);
    
    // Reset again for the real game session
    initPlayer(p1, 0);
    initPlayer(p2, 1);
}

// AGENT 1: The Greedy Builder (Prioritizes Wonder)
int agent_GreedyBuilder(Player *p, Card left, Card mid, Card right) {
    // 1. PRIMARY GOAL: Get Gold (Best wildcard)
    if (left.type == RESOURCE && left.resource == 5) return 1;
    if (right.type == RESOURCE && right.resource == 5) return 3;
    
    // 2. SECONDARY GOAL: Get any visible standard resource we still need
    if (left.type == RESOURCE) return 1;
    if (right.type == RESOURCE) return 3;
    
    // 3. BACKUP PLAN: If no resources are visible, look for a safe point floor (Blue card)
    // instead of blindly betting on the middle deck.
    if (left.type == VICTORY) return 1;
    if (right.type == VICTORY) return 3;
    
    // 4. LAST RESORT: Only gamble on center if everything visible is useless (e.g., empty or bad military)
    return 2; 
}

// AGENT 2: The Warlord (Prioritizes Military)
int agent_Warlord(Player *p, Card left, Card mid, Card right) {
    // 1. PRIMARY GOAL: Snatch temporary shields with horns to force a fight
    if (left.type == MILITARY && left.horns > 0) return 1;
    if (right.type == MILITARY && right.horns > 0) return 3;
    
    // 2. SECONDARY GOAL: Build defensive baseline with permanent shields
    if (left.type == MILITARY) return 1;
    if (right.type == MILITARY) return 3;
    
    // 3. BACKUP PLAN: If no military cards are visible, grab Gold to speed up the game,
    // or a victory card to maintain a score pacing.
    if (left.type == RESOURCE && left.resource == 5) return 1;
    if (right.type == RESOURCE && right.resource == 5) return 3;
    
    if (left.type == VICTORY) return 1;
    if (right.type == VICTORY) return 3;
    
    // 4. LAST RESORT: Gamble on center
    return 2;
}

// AGENT 3: The Balanced (Science early, Victory late)
int agent_Balanced(Player *p, Card left, Card mid, Card right) {
    // 1. PRIMARY GOAL: Complete Science pairings for massive Progress Token spikes (+4 VP)
    if (left.type == SCIENCE && p->science_counts[left.science_symbol] > 0) return 1;
    if (right.type == SCIENCE && p->science_counts[right.science_symbol] > 0) return 3;
    
    // 2. SECONDARY GOAL: Snatch high-value items (Cat or high VP cards)
    if (left.type == VICTORY || left.has_cat) return 1;
    if (right.type == VICTORY || right.has_cat) return 3;
    
    // 3. BACKUP PLAN: Grab any visible science symbol to start a new set
    if (left.type == SCIENCE) return 1;
    if (right.type == SCIENCE) return 3;
    
    // 4. SECOND BACKUP: Grab any standard resource to chip away at the Wonder
    if (left.type == RESOURCE) return 1;
    if (right.type == RESOURCE) return 3;

    // 5. LAST RESORT: Gamble on center
    return 2;
}

// --- Main Simulation Loop ---
int main(){

    // Setup
    srand(time(NULL));
    Game game;
    int n;

    runIntegrationTest(&game);

    printTitle();
    waitForEnter();

    printf("\n" CYN"Welcome to 7 Wonders Architects (C Edition)\n");
    printf("Enter number of players (2-7): " RESET);
    scanf("%d", &n);
    if (n < 2 || n > MAX_PLAYERS) n = 3; // Default safety

    int player_types[MAX_PLAYERS] = {0}; // 0:Human, 1:Builder, 2:Warlord, 3:Balanced

    for (int i = 0; i < n; i++) {
        printf("\nSelect Type for Player %d:\n", i + 1);
        printf(" [0] Human\n [1] AI: Greedy Builder\n [2] AI: Warlord\n [3] AI: Balanced Strategist\nChoice: ");
        scanf("%d", &player_types[i]);
    }

    // Initialize Game State
    game.num_players = n;
    game.current_player = 0;
    game.conflict_tokens_flipped = 0;
    game.cat_owner_id = -1;

    // Initialize Players & Wonders
    for (int i = 0; i < n; i++) {
        memset(&game.players[i], 0, sizeof(Player));
        game.players[i].id = i;
        for (int j = 0; j < MAX_STAGES; j++) {
            game.players[i].stages[j].req_count = (j < 3) ? 2 : 3;
            game.players[i].stages[j].must_be_diff = j % 2;
            game.players[i].stages[j].vp = 3 + j;
            game.players[i].stages[j].built = 0;
        }
        // Initialize their personal table piles
        game.table_piles[i].top = 0;
        for(int k = 0; k < 10; k++) {
            pushCard(&game.table_piles[i], generateRandomCard());
        }
    }

    // Initialize & Shuffle Central Deck
    fillDeck(&game.central_deck);

    // Main Game Loop
    printf("\n--- GAME START ---\n");
    int gameOver = 0;
    while (!gameOver) {
        clearScreen();

        Player *p = &game.players[game.current_player];
        int rightIdx = (p->id + 1) % game.num_players;

        // --- 1. HEADER ---
        printf(CYN "================  PLAYER %d's TURN  ================" RESET "\n", p->id+1);
        printf(" Conflict Tokens: [" RED);
        for(int i=0; i<3; i++) printf(i < game.conflict_tokens_flipped ? "X" : ".");
        printf(RESET "]\n\n");

        // --- 2. THE DECKS (Side-by-Side) ---
        Card cLeft = peekCard(&game.table_piles[p->id]);
        Card cMid  = peekCard(&game.central_deck);
        Card cRight = peekCard(&game.table_piles[rightIdx]);

        int canSeeMid = (game.cat_owner_id == p->id);

        if (game.cat_owner_id == p->id) {
            printf(MAG "\n✨ CAT SENSE: You peeked at the Center Deck and saw: " RESET);
            printCardShort(cMid);
            printf("\n");
        }
        
        renderDecks(cLeft, cMid, cRight,canSeeMid);

        // --- 3. PLAYER INVENTORY ---
        printf("\n--- YOUR STASH ---\n");
        printPlayerStatus(p,game.cat_owner_id); 

        
        // --- 4. INPUT (Human vs AI Controller) ---
        int choice = 0;
        int pType = player_types[p->id];

        if (pType == 0) {
            // HUMAN PLAYER
            printf("\nYour turn, Player %d! Choose a deck (1-3) or [0] to Exit: ", p->id + 1);
            if (scanf(" %d", &choice) != 1 || choice == 0) break;
        } else {
            // AI PLAYER
            printf(MAG "\nAI Player %d (%s) is thinking..." RESET, p->id + 1, 
                   (pType == 1 ? "Builder" : pType == 2 ? "Warlord" : "Balanced"));
            
            // Call the corresponding agent function
            if (pType == 1) choice = agent_GreedyBuilder(p, cLeft, cMid, cRight);
            else if (pType == 2) choice = agent_Warlord(p, cLeft, cMid, cRight);
            else if (pType == 3) choice = agent_Balanced(p, cLeft, cMid, cRight);

            // Small delay so the human can see the AI's choice
            #ifdef _WIN32
                Sleep(1500); 
            #else
                usleep(1500000); 
            #endif
            printf(YEL " chose Deck %d\n" RESET, choice);
        }


        // Execute Draw
        Card drawn;

        if (choice == 1) {
            drawn = popCard(&game.table_piles[p->id]);    // LEFT
        } 
        else if (choice == 2) {
            drawn = popCard(&game.central_deck);         // CENTER (Hidden)
        } 
        else if (choice == 3) {
            drawn = popCard(&game.table_piles[rightIdx]); // RIGHT
        }
        else {
            printf(RED "Invalid choice! Defaulting to Center Deck...\n" RESET);
            drawn = popCard(&game.central_deck);
        }

        if (drawn.id == -1) {
            printf("That pile is empty! Drawing from center instead...\n");
            drawn = popCard(&game.central_deck);
        }

        // --- VISUAL FEEDBACK AFTER DRAW ---
        printf("\n" CYN "--> ACTION: " RESET "You drew a ");
        printCardShort(drawn);
        printf("\n");

        // Apply Card Effects

        // --- 5. PROCESS THE DRAW ---
        if (drawn.type == RESOURCE) {
            // Index 0-4 are Stone, Wood, Clay, Papyrus, Glass
            // Index 5 is Gold
            if (drawn.resource == 5) { 
                p->gold++;
                printf(YEL "⭐ GOLD ACQUIRED! (Total Gold: %d)\n" RESET, p->gold);
            } else if (drawn.resource >= 0 && drawn.resource <= 4) {
                p->resources[drawn.resource]++;
                printf("\n--> You drew: ");
                printf("Gained: %s (Current: %d)\n", getResourceName(drawn.resource), p->resources[drawn.resource]);
            }
        } 
        else if (drawn.type == MILITARY) {
            if (drawn.horns > 0) {
                p->temporary_shields += drawn.shields;
                game.conflict_tokens_flipped += drawn.horns;
                if (game.conflict_tokens_flipped >= TOTAL_CONFLICT_TOKENS) {
                    resolveMilitaryConflict(&game);
                }
            } else {
                p->permanent_shields += drawn.shields;
            }
            p->shields = p->permanent_shields + p->temporary_shields;
        }
        else if (drawn.type == SCIENCE) {
            handleScienceCard(p, drawn);
        }
        else if (drawn.type == VICTORY) {
            p->total_vp += drawn.vp;
            if (drawn.has_cat) {
                game.cat_owner_id = p->id;
            }
        }

        // --- TURN TERMINATION & EXIT CONTROLLER ---
        printf("Press [" RED "Enter" RESET "] to proceed to the next turn, or type [" RED "q" RESET "] + Enter to Exit: \n");
        
        char exit_check[10];
        // Read user input string safely
        if (fgets(exit_check, sizeof(exit_check), stdin) != NULL) {
            // If they type 'q', 'Q', or '0', break the simulation loop immediately
            if (exit_check[0] == 'q' || exit_check[0] == 'Q' || exit_check[0] == '0') {
                printf(RED "\nSimulation terminated by user. Proceeding to final standings...\n" RESET);
                break; 
            }
        }
        getchar();

        // Check for Building
        buildWonderStage(p,&game);

        // Check End Condition
        if (p->current_stage >= MAX_STAGES) {
            printf("\n!!! PLAYER %d COMPLETED THEIR WONDER !!!\n", p->id+1);
            gameOver = 1;
        } else {
            game.current_player = (game.current_player + 1) % n;
        }
    }

    // --- Final Scoring & Cleanup ---
    printf("\n" CYN "========================================" RESET "\n");
    printf(CYN "           FINAL SCOREBOARD             " RESET "\n");
    printf(CYN "========================================" RESET "\n");
    
    int winner = -1;
    int maxScore = -1;
    int bestRank = 999; 
    
    for (int i = 0; i < n; i++) {
        Player *p = &game.players[i];
        
        // Calculate Score
        int score = p->total_vp + p->military_victory_tokens;
        for (int j = 0; j < MAX_STAGES; j++) {
            if (p->stages[j].built) score += p->stages[j].vp;
        }
        
        // Add Cat Points
        if (game.cat_owner_id == i) score += 2;

        printf(" Player %d: %d Points", i + 1, score);
        if (game.cat_owner_id == i) printf(" (Includes +2 for the 🐱)");
        if (p->finish_rank == 1) printf(GRN " [Wonder Finished First!]" RESET);
        printf("\n");

        // WINNER DETERMINATION WITH TIE-BREAKER
        if (score > maxScore) {
            maxScore = score;
            winner = i + 1;
            bestRank = p->finish_rank;
        } 
        else if (score == maxScore) {
            // TIE-BREAKER: Official rule - who finished first?
            // A finish_rank of 1 beats 2, and 2 beats 0 (didn't finish)
            if (p->finish_rank > 0 && (bestRank == 0 || p->finish_rank < bestRank)) {
                winner = i + 1;
                bestRank = p->finish_rank;
            }
        }
    }

    printf("\n" CYN "  🏆 CONGRATULATIONS PLAYER %d! 🏆" RESET "\n\n", winner);

    return 0;
}

