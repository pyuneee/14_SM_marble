#ifdef _WIN32
#include <windows.h>
#endif
#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

typedef struct {
    char name[MAX_CHARNAME];
    int position, energy, credit, threshold;
} Player;

static Player *players;
static int player_nr, board_nr, food_nr, festival_nr;
static int lab_position = -1;
static int winner = -1;
static int stopped;

static int readLine(char *buf, int size)
{
    int c;
    if (!fgets(buf, size, stdin)) { stopped = 1; return 0; }
    if (!strchr(buf, '\n')) while ((c = getchar()) != '\n' && c != EOF) {}
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

static int addObject(int list, const char *name, int type, int credit, int energy, int grade)
{
    void *obj = smmObj_genObject(name, type, credit, energy, grade);
    if (!obj) return 0;
    if (smmdb_addTail(list, obj) != 0) { free(obj); return 0; }
    return 1;
}

/* Load each row into the database. The list length follows the file. */
static int loadConfig(const char *path, int list)
{
    FILE *fp = fopen(path, "r");
    char line[1024], name[MAX_CHARNAME], extra;
    int type, credit, energy, count = 0, n;
    if (!fp) { printf("Cannot open %s\n", path); return -1; }
    while (fgets(line, sizeof line, fp)) {
        if (line[strspn(line, " \t\r\n")] == '\0') continue;
        type = credit = energy = 0;
        if (list == LISTNO_NODE) {
            n = sscanf(line, "%199s %d %d %d %c", name, &type, &credit, &energy, &extra);
            if (n != 4 || type < 0 || type > 6 || (count == 0 && type != home)
                || credit < 0 || energy < 0) goto invalid;
            if (type == laboratory && lab_position < 0) lab_position = count;
        } else if (list == LISTNO_FOODCARD) {
            if (sscanf(line, "%199s %d %c", name, &energy, &extra) != 2) goto invalid;
        } else {
            if (sscanf(line, "%199s %c", name, &extra) != 1) goto invalid;
        }
        if (!addObject(list, name, type, credit, energy, -1)) goto invalid;
        count++;
    }
    fclose(fp);
    printf("%s: %d items\n", path, count);
    return count;
invalid:
    printf("Invalid configuration or memory error: %s, item %d\n", path, count+1);
    fclose(fp);
    return -1;
}

static int generatePlayers(void)
{
    char line[256], extra;
    int i;
    do {
        printf("Input No. of players (1 ~ %d): ", MAX_PLAYER);
        if (!readLine(line, sizeof line)) return 0;
    } while (sscanf(line, "%d %c", &player_nr, &extra) != 1 || player_nr < 1 || player_nr > MAX_PLAYER);
    players = calloc((size_t)player_nr, sizeof *players);
    if (!players) return 0;
    for (i = 0; i < player_nr; i++) {
        do {
            printf("Input player %d name: ", i+1);
            if (!readLine(players[i].name, MAX_CHARNAME)) return 0;
        } while (!players[i].name[0]);
        players[i].energy = smmObj_getEnergy(smmdb_getData(LISTNO_NODE, 0));
    }
    return 1;
}

static double calcAverageGrade(int player)
{
    int i, list = LISTNO_OFFSET_GRADE + player, credits = 0;
    double points = 0;
    for (i = 0; i < smmdb_len(list); i++) {
        void *obj = smmdb_getData(list, i);
        int c = smmObj_getCredit(obj);
        credits += c;
        points += c * smmObj_getGradeScore(smmObj_getGrade(obj));
    }
    return credits ? points / credits : 0;
}

static void printGrades(int player)
{
    int i, list = LISTNO_OFFSET_GRADE + player;
    printf("Grades for %s (average %.2f):\n", players[player].name, calcAverageGrade(player));
    for (i = 0; i < smmdb_len(list); i++) {
        void *obj = smmdb_getData(list, i);
        printf("  %s (%d credits): %s\n", smmObj_getName(obj), smmObj_getCredit(obj),
               smmObj_getGradeName(smmObj_getGrade(obj)));
    }
}

static int findGrade(int player, const char *name)
{
    int i, list = LISTNO_OFFSET_GRADE + player;
    for (i = 0; i < smmdb_len(list); i++)
        if (!strcmp(name, smmObj_getName(smmdb_getData(list, i)))) return 1;
    return 0;
}

static int rolldie(int player)
{
    char line[256];
    do {
        printf("Press Enter to roll (g: grades, q: quit): ");
        if (!readLine(line, sizeof line)) return 0;
        if (!strcmp(line, "q")) { stopped = 1; return 0; }
        if (!strcmp(line, "g")) printGrades(player);
    } while (!strcmp(line, "g"));
    return rand() % MAX_DIE + 1;
}

static void printPlayerStatus(void)
{
    int i;
    puts("\n================ PLAYER STATUS ================");
    for (i = 0; i < player_nr; i++) {
        Player *p = &players[i];
        printf("%s at %d.%s%s, credit: %d, energy: %d\n", p->name, p->position,
               smmObj_getName(smmdb_getData(LISTNO_NODE, p->position)),
               p->threshold ? " (experiment)" : "", p->credit, p->energy);
    }
}

static void goForward(int player, int step)
{
    Player *p = &players[player];
    int i;
    for (i = 0; i < step; i++) {
        void *obj;
        p->position = (p->position + 1) % board_nr;
        obj = smmdb_getData(LISTNO_NODE, p->position);
        printf(" -> %s\n", smmObj_getName(obj));
        if (p->position == 0) {
            p->energy += smmObj_getEnergy(obj);
            printf("Home: energy charged, total %d\n", p->energy);
            if (p->credit >= GRADUATE_CREDIT) { winner = player; return; }
        }
    }
}

static void actionNode(int player)
{
    Player *p = &players[player];
    void *obj = smmdb_getData(LISTNO_NODE, p->position);
    const char *name = smmObj_getName(obj);
    int energy = smmObj_getEnergy(obj), credit = smmObj_getCredit(obj), grade, roll;
    char line[256];
    switch (smmObj_getType(obj)) {
    case lecture:
        if (findGrade(player, name)) { puts("Already taken this lecture."); break; }
        if (p->energy < energy) { puts("Not enough energy for this lecture."); break; }
        do {
            printf("Lecture %s (%d credits, %d energy): join or drop? ", name, credit, energy);
            if (!readLine(line, sizeof line)) return;
        } while (strcmp(line, "join") && strcmp(line, "drop"));
        if (!strcmp(line, "drop")) { puts("Lecture dropped."); break; }
        grade = rand() % 9;
        if (!addObject(LISTNO_OFFSET_GRADE + player, name, lecture, credit, energy, grade)) {
            puts("Could not save lecture."); stopped = 1; break;
        }
        p->credit += credit;
        p->energy -= energy;
        printf("Lecture completed: %s, grade %s, credit %d, energy %d\n",
               name, smmObj_getGradeName(grade), p->credit, p->energy);
        break;
    case restaurant:
        p->energy += energy;
        printf("Restaurant %s: energy +%d, total %d\n", name, energy, p->energy);
        break;
    case laboratory:
        if (!p->threshold) { puts("No experiment scheduled."); break; }
        printf("Experiment threshold: %d\n", p->threshold);
        roll = rolldie(player);
        if (stopped) return;
        p->energy -= energy;
        printf("Experiment roll: %d, energy: %d\n", roll, p->energy);
        if (roll >= p->threshold) { p->threshold = 0; puts("Experiment success!"); }
        else puts("Experiment failed. Try next turn.");
        break;
    case home:
        break; /* already charged during movement */
    case experiment:
        p->position = lab_position;
        p->threshold = rand() % MAX_DIE + 1;
        printf("Go to lab: %s, threshold %d\n",
               smmObj_getName(smmdb_getData(LISTNO_NODE, lab_position)), p->threshold);
        break;
    case foodChance:
        if (!food_nr) { puts("No food cards."); break; }
        printf("Press Enter to pick a food card: ");
        if (!readLine(line, sizeof line)) return;
        obj = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
        energy = smmObj_getEnergy(obj);
        p->energy += energy;
        printf("Food: %s, energy change %+d, total %d\n", smmObj_getName(obj), energy, p->energy);
        break;
    case festival:
        if (!festival_nr) { puts("No festival cards."); break; }
        printf("Press Enter to pick a festival card: ");
        if (!readLine(line, sizeof line)) return;
        obj = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
        printf("MISSION: %s\nPress Enter when finished: ", smmObj_getName(obj));
        readLine(line, sizeof line);
        break;
    }
}

int main(void)
{
    int player = 0, i, die;
    /* Use the same encoding as the UTF-8 configuration files on Windows. */
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    srand((unsigned)time(NULL));
    board_nr = loadConfig(BOARDFILEPATH, LISTNO_NODE);
    food_nr = loadConfig(FOODFILEPATH, LISTNO_FOODCARD);
    festival_nr = loadConfig(FESTFILEPATH, LISTNO_FESTCARD);
    if (board_nr <= 0 || food_nr < 0 || festival_nr < 0) return 1;
    for (i = 0; i < board_nr; i++) {
        if (smmObj_getType(smmdb_getData(LISTNO_NODE, i)) == experiment && lab_position < 0) {
            puts("Experiment requires a laboratory."); return 1;
        }
    }
    if (!generatePlayers()) { free(players); return 1; }
    while (winner < 0 && !stopped) {
        printPlayerStatus();
        printf("\nTurn: %s\n", players[player].name);
        if (players[player].threshold) actionNode(player);
        else {
            die = rolldie(player);
            if (stopped) break;
            printf("Dice: %d\n", die);
            goForward(player, die);
            if (winner < 0) actionNode(player);
        }
        player = (player + 1) % player_nr;
    }
    if (winner >= 0) {
        printf("\nCongratulations! %s graduates with %d credits!\n", players[winner].name, players[winner].credit);
        printGrades(winner);
    }
    free(players);
    /* The supplied database has no safe whole-list destructor.
       Its process-lifetime allocations are reclaimed on program exit. */
    return 0;
}
