#ifndef SE_INCL_DEMOTEST_H
#define SE_INCL_DEMOTEST_H

class CPlayer;
// declares TestArena(), ctl_bAimAtEnemies and the demo behaviour record (DemoTest.cpp)
void DemoTest_Init(void);
// with ctl_bAimAtEnemies, turns the local player's next action at the nearest enemy:
// DemoTest_TickAim picks it each tick (game thread), DemoTest_Aim applies it to the
// input being composed (timer thread)
void DemoTest_TickAim(CPlayer *pen);
void DemoTest_Aim(CPlayer *pen);

#endif
