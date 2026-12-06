#ifndef smm_object_h
#define smm_object_h
typedef enum { lecture, restaurant, laboratory, home, experiment, foodChance, festival } smmNode_e;
typedef enum { Aplus, Azero, Aminus, Bplus, Bzero, Bminus, Cplus, Czero, Cminus } smmGrade_e;
void *smmObj_genObject(const char *name, int type, int credit, int energy, int grade);
const char *smmObj_getName(const void *obj);
int smmObj_getType(const void *obj);
int smmObj_getCredit(const void *obj);
int smmObj_getEnergy(const void *obj);
int smmObj_getGrade(const void *obj);
const char *smmObj_getNodeName(int type);
const char *smmObj_getGradeName(int grade);
double smmObj_getGradeScore(int grade);
#endif
