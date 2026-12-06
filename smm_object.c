#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

/* All four kinds of game objects share this private structure. */
typedef struct {
    char name[MAX_CHARNAME];
    int type, credit, energy, grade;
} smmObject_t;

void *smmObj_genObject(const char *name, int type, int credit, int energy, int grade)
{
    smmObject_t *obj = malloc(sizeof *obj);
    if (obj == NULL) return NULL;
    strncpy(obj->name, name, MAX_CHARNAME - 1);
    obj->name[MAX_CHARNAME - 1] = '\0';
    obj->type = type;
    obj->credit = credit;
    obj->energy = energy;
    obj->grade = grade;
    return obj;
}
const char *smmObj_getName(const void *obj) { return ((const smmObject_t *)obj)->name; }
int smmObj_getType(const void *obj) { return ((const smmObject_t *)obj)->type; }
int smmObj_getCredit(const void *obj) { return ((const smmObject_t *)obj)->credit; }
int smmObj_getEnergy(const void *obj) { return ((const smmObject_t *)obj)->energy; }
int smmObj_getGrade(const void *obj) { return ((const smmObject_t *)obj)->grade; }
const char *smmObj_getNodeName(int type)
{
    static const char *names[] = {"lecture","restaurant","laboratory","home","experiment","food chance","festival"};
    return type >= 0 && type < 7 ? names[type] : "unknown";
}
const char *smmObj_getGradeName(int grade)
{
    static const char *names[] = {"A+","A0","A-","B+","B0","B-","C+","C0","C-"};
    return grade >= 0 && grade < 9 ? names[grade] : "-";
}
double smmObj_getGradeScore(int grade)
{
    static const double scores[] = {4.3,4.0,3.7,3.3,3.0,2.7,2.3,2.0,1.7};
    return grade >= 0 && grade < 9 ? scores[grade] : 0.0;
}
