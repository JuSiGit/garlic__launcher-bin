/*
 * garlic_launcher — payload GoldHEN (.bin) qui lance Garlic LLM (Title ID PSAI00001)
 * puis se termine. Pensé pour le BinLoader de GoldHEN (port 9090).
 *
 * Le BinLoader jailbreake déjà le processus hôte avant de nous exécuter
 * (voir klog : "found and jailbroken target process"). On se contente donc
 * de charger libSceSystemService, d'y résoudre sceSystemServiceLaunchApp, de
 * récupérer l'utilisateur connecté, et de lancer l'app.
 *
 * SDK : Scene-Collective/ps4-payload-sdk (lignée CTurt > IDC > xvortex > stooged).
 */
 
#include "ps4.h"
 
/* Title ID de Garlic LLM 9B (et du pack dual). Modifiable au besoin. */
#define GARLIC_TITLE_ID "PSAI00001"
 
/* Paramètre de lancement, repris du daemon app_control (PS4 Manager Tools AJ),
 * qui lance avec succès des apps en 9.00/11.00. */
typedef struct {
  uint32_t sz;           /* sizeof(LncAppParam) */
  uint32_t user_id;      /* ID d'un utilisateur réellement connecté */
  uint32_t app_opt;      /* 0 */
  uint64_t crash_report; /* 0 */
  uint32_t check_flag;   /* 0 = aucun */
} LncAppParam;
 
/* Sur PS4, libSceSystemService.sprx exporte le lancement sous le nom
 * sceSystemServiceLaunchApp (sceLncUtilLaunchApp n'est pas exporté par nom :
 * test du 2026-12-09, « non resolu »). Même signature, même LncAppParam.
 * Réf. : LightningMods/PS4-daemon-writeup, barisyild/airpsx (port PS4). */
int (*sceSystemServiceLaunchApp)(const char *title_id, const char *argv[], LncAppParam *param);
 
int _main(void) {
  initKernel();
  initLibc();
  initNetwork();
  initModule();
  initSysUtil(); /* initialise aussi UserService (getInitialUser) */
 
  printf_notification("Garlic launcher: demarrage");
 
  int sysSvc = sceKernelLoadStartModule(
      "/system/common/lib/libSceSystemService.sprx", 0, 0, 0, NULL, NULL);
  if (sysSvc <= 0) {
    printf_notification("Garlic launcher: libSceSystemService introuvable (0x%08x)", sysSvc);
    return 0;
  }
 
  sceSystemServiceLaunchApp = NULL;
  RESOLVE(sysSvc, sceSystemServiceLaunchApp);
  if (!sceSystemServiceLaunchApp) {
    printf_notification("Garlic launcher: sceSystemServiceLaunchApp non resolu");
    return 0;
  }
 
  /* Utilisateur connecté. Les fonctions getInitialUser()/getUserIDList() du SDK
   * échouent si UserService est déjà initialisé dans le processus hôte
   * (test du 2026-12-09 : « aucun utilisateur connecte »). On le fait nous-mêmes
   * en tolérant l'erreur « déjà initialisé » (0x80960003). */
  int userSvc = sceKernelLoadStartModule(
      "/system/common/lib/libSceUserService.sprx", 0, 0, 0, NULL, NULL);
  int (*usInit)(void *) = NULL;
  int (*usInitialUser)(int32_t *) = NULL;
  int (*usLoginList)(SceUserServiceLoginUserIdList *) = NULL;
  getFunctionAddressByName(userSvc, "sceUserServiceInitialize", &usInit);
  getFunctionAddressByName(userSvc, "sceUserServiceGetInitialUser", &usInitialUser);
  getFunctionAddressByName(userSvc, "sceUserServiceGetLoginUserIdList", &usLoginList);
 
  int rInit = usInit ? usInit(NULL) : -1;
  int32_t user_id = -1;
  int rInitial = -1, rList = -1;
  if (usInitialUser) {
    rInitial = usInitialUser(&user_id);
    if (rInitial != 0) user_id = -1;
  }
  if (user_id == -1 || user_id == 0) {
    SceUserServiceLoginUserIdList list;
    memset(&list, 0xFF, sizeof(list));
    if (usLoginList) rList = usLoginList(&list);
    if (rList == 0) {
      for (int i = 0; i < SCE_USER_SERVICE_MAX_LOGIN_USERS; i++) {
        if (list.userId[i] != -1 && list.userId[i] != 0) {
          user_id = list.userId[i];
          break;
        }
      }
    }
  }
  if (user_id == -1 || user_id == 0) {
    printf_notification("Garlic launcher: aucun utilisateur (mod %x init %x initial %x liste %x)",
                        userSvc, rInit, rInitial, rList);
    return 0;
  }
 
  LncAppParam param;
  memset(&param, 0, sizeof(param));
  param.sz = sizeof(param);
  param.user_id = (uint32_t)user_id;
 
  int res = sceSystemServiceLaunchApp(GARLIC_TITLE_ID, NULL, &param);
  if (res < 0) {
    printf_notification("Garlic launcher: echec lancement (0x%08x)", res);
  } else {
    printf_notification("Garlic launcher: " GARLIC_TITLE_ID " lance (appId %d)", res);
  }
  return 0;
}
 
