#include "Game/Boss/TombSpiderActionBase.h"
#include "Game/Boss/TombSpider.h"
#include "Game/Boss/TombSpiderFunction.h"
#include "Game/Boss/TombSpiderGland.h"
#include "Game/Boss/TombSpiderVitalSpot.h"
#include "Game/LiveActor/HitSensor.h"
#include "Game/MapObj/SpiderThread.h"

#include "Game/Util.h"
#include "SpiderThreadExt.h"

// NOTE: this function order is how it appears in the debug symbol map, because that order lets the .data section match.
// Writing directly as the release symbol map produces incorrect .data order.

namespace {
    static const s32 sEnergyMax = 3;
    static const s32 sStepAttackLoopSensorValidate = 20;
    static const s32 sStepAttackLoopMin = 30;
    static const s32 sStepChanceStartEndSign1 = -480;
    static const s32 sStepChanceStartEndSign2 = -240;
    static const f32 sChanceStartEndSignAnimRate1 = 1.0f;
    static const f32 sChanceStartEndSignAnimRate2 = 2.0f;
    static const s32 sStepChanceEndDemo = 120;
    static const s32 sStepChanceEndAnim = 30;
}  // namespace

TombSpiderActionBase::TombSpiderActionBase(TombSpider* pParent, const char* pName)
    : ActorStateBase< TombSpider >(pName, pParent), mRotateAccel(0.0f), mRotateSpeed(0.0f), mHitStep(-1), mWaitTime(0),
      mAttackTime(0), mEnergy(sEnergyMax), mPosZ(0.0f), mInDemo(true) {
}

void TombSpiderActionBase::init() {
    kill();
}

void TombSpiderActionBase::appear() {
    mPosZ = mHost->mTranslation.z;
    mEnergy = sEnergyMax;
    mIsDead = false;
}

bool TombSpiderActionBase::updateWait(s32 minWaitTime, s32 maxWaitTime) {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "Wait");

        if (!TombSpiderFunction::getGlandFrontL(mHost)->isDamage()) {
            MR::startAction(TombSpiderFunction::getGlandFrontL(mHost), "Wait");
        }

        if (!TombSpiderFunction::getGlandFrontR(mHost)->isDamage()) {
            MR::startAction(TombSpiderFunction::getGlandFrontR(mHost), "Wait");
        }

        if (!TombSpiderFunction::getGlandRearL(mHost)->isDamage()) {
            MR::startAction(TombSpiderFunction::getGlandRearL(mHost), "Wait");
        }

        if (!TombSpiderFunction::getGlandRearR(mHost)->isDamage()) {
            MR::startAction(TombSpiderFunction::getGlandRearR(mHost), "Wait");
        }

        mWaitTime = MR::getRandom(minWaitTime, maxWaitTime);
    }

    if (MR::isStep(this, mWaitTime)) {
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateDamageEye() {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "EyeDamage");
        TombSpiderFunction::endAcid(mHost);
        MR::startSound(mHost, "SE_BM_TSPIDER_DAMAGE_EYE", -1, -1);
        MR::shakeCameraNormal();
    }

    if (MR::isBckStopped(mHost)) {
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateDamageHip() {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "HipDamage");
        TombSpiderFunction::endAcid(mHost);
        MR::startSound(mHost, "SE_BM_TSPIDER_DAMAGE_HIP", -1, -1);
        MR::shakeCameraNormal();
    }

    if (MR::isBckStopped(mHost)) {
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateDamageGland() {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "GlandDamage");
        MR::shakeCameraNormal();
        TombSpiderFunction::endAcid(mHost);
        TombSpiderFunction::invalidateAttackSensor(mHost);
        MR::startSound(mHost, "SE_BM_TSPIDER_DAMAGE_GLAND", -1, -1);
    }

    if (MR::isBckStopped(mHost)) {
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateAttackStart() {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "AttackStart");

        if (TombSpiderFunction::isAttackEnable(TombSpiderFunction::getGlandFrontL(mHost))) {
            MR::startAction(TombSpiderFunction::getGlandFrontL(mHost), "AttackStart");
        }

        if (TombSpiderFunction::isAttackEnable(TombSpiderFunction::getGlandFrontR(mHost))) {
            MR::startAction(TombSpiderFunction::getGlandFrontR(mHost), "AttackStart");
        }

        if (TombSpiderFunction::isAttackEnable(TombSpiderFunction::getGlandRearL(mHost))) {
            MR::startAction(TombSpiderFunction::getGlandRearL(mHost), "AttackStart");
        }

        if (TombSpiderFunction::isAttackEnable(TombSpiderFunction::getGlandRearR(mHost))) {
            MR::startAction(TombSpiderFunction::getGlandRearR(mHost), "AttackStart");
        }

        MR::startSound(mHost, "SE_BM_TSPIDER_PRE_ACID", -1, -1);
    }

    if (MR::isBckStopped(mHost)) {
        return true;
    }

    MR::startLevelSound(mHost, "SE_BM_LV_TSPIDER_PRE_ACID", -1, -1, -1);
    return false;
}

bool TombSpiderActionBase::updateAttackLoop(s32 minAttackTime, s32 maxAttackTime, f32 rotateAccel, f32 maxRotateSpeed) {
    if (MR::isFirstStep(this)) {
        mRotateSpeed = 0.0f;

        if (TombSpiderFunction::isRotateLeftToPlayer(mHost)) {
            MR::startAction(mHost, "AttackLoopL");
            mRotateAccel = rotateAccel;
        } else {
            MR::startAction(mHost, "AttackLoopR");
            mRotateAccel = -rotateAccel;
        }

        if (TombSpiderFunction::isAttackEnable(TombSpiderFunction::getGlandFrontL(mHost))) {
            MR::startAction(TombSpiderFunction::getGlandFrontL(mHost), "AttackLoop");
        }

        if (TombSpiderFunction::isAttackEnable(TombSpiderFunction::getGlandFrontR(mHost))) {
            MR::startAction(TombSpiderFunction::getGlandFrontR(mHost), "AttackLoop");
        }

        if (TombSpiderFunction::isAttackEnable(TombSpiderFunction::getGlandRearL(mHost))) {
            MR::startAction(TombSpiderFunction::getGlandRearL(mHost), "AttackLoop");
        }

        if (TombSpiderFunction::isAttackEnable(TombSpiderFunction::getGlandRearR(mHost))) {
            MR::startAction(TombSpiderFunction::getGlandRearR(mHost), "AttackLoop");
        }

        TombSpiderFunction::startAcid(mHost);
        mHitStep = -1;
        mAttackTime = MR::getRandom(minAttackTime, maxAttackTime);
    }

    if (MR::isStep(this, sStepAttackLoopSensorValidate)) {
        TombSpiderFunction::validateAttackSensor(mHost);
    }

    mRotateSpeed += mRotateAccel;
    mRotateSpeed = MR::clamp(mRotateSpeed, -maxRotateSpeed, maxRotateSpeed);
    mHost->mRotation.z += mRotateSpeed;
    mHost->mRotation.z = MR::repeat(mHost->mRotation.z, 0.0f, 360.0f);

    MR::startLevelSound(mHost, "SE_BM_LV_TSPIDER_ACID", -1, -1, -1);

    if (mHitStep >= 0 && MR::isStep(this, mHitStep + sStepAttackLoopMin)) {
        TombSpiderFunction::endAcid(mHost);
        return true;
    }

    if (MR::isGreaterStep(this, mAttackTime)) {
        TombSpiderFunction::endAcid(mHost);
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateAttackEnd() {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "AttackEnd");
        MR::startSound(mHost, "SE_BM_TSPIDER_ACID_END", -1, -1);
    }

    if (MR::isBckStopped(mHost)) {
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateChanceStart() {
    if (mInDemo) {
        return updateChanceStartDemo();
    } else {
        return updateChanceStartNoDemo();
    }
}

bool TombSpiderActionBase::updateChanceStartNoDemo() {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "ChanceStart");

        TombSpiderFunction::getVitalSpotC(mHost)->startChance();
        TombSpiderFunction::getVitalSpotL(mHost)->startChance();
        TombSpiderFunction::getVitalSpotR(mHost)->startChance();

        TombSpiderFunction::invalidateMainPartsSensor(mHost);
        TombSpiderFunction::invalidateGlandSensor(mHost);

        mHost->getSensor("body")->validate();
    }

    if (MR::isBckStopped(mHost)) {
        mHost->getSensor("body")->invalidate();
        TombSpiderFunction::validateVitalSpotSensor(mHost);
        MR::onSwitchA(mHost);
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateChanceStartDemo() {
    if (MR::isFirstStep(this)) {
        TombSpiderFunction::invalidateMainPartsSensor(mHost);
        TombSpiderFunction::invalidateGlandSensor(mHost);
        TombSpiderFunction::validateVitalSpotSensor(mHost);
        TombSpiderFunction::startTombSpiderDemo(mHost, "チャンス開始", "チャンス開始[トゥームスパイダー]");

        MR::sendMsgToAllLiveActor(ACTMES_TOMB_SPIDER_DEMO_START, nullptr);
        MR::startAction(mHost, "ChanceStart");

        TombSpiderFunction::getVitalSpotC(mHost)->startChance();
        TombSpiderFunction::getVitalSpotL(mHost)->startChance();
        TombSpiderFunction::getVitalSpotR(mHost)->startChance();
    }

    if (MR::isBckStopped(mHost)) {
        TombSpiderFunction::endTombSpiderDemo(mHost, "チャンス開始", "チャンス開始[トゥームスパイダー]");
        MR::onSwitchA(mHost);
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateChanceWait(s32 waitEndTime) {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "ChanceWait");
        TombSpiderFunction::killThreadAttacherAll(mHost);
        MR::startSpiderThreadChance();
    }

    if (MR::isStep(this, waitEndTime + sStepChanceStartEndSign1)) {
        MR::startAction(mHost, "ChanceWaitEndSign");
        MR::setBckRate(mHost, sChanceStartEndSignAnimRate1);
    }

    if (MR::isBckOneTimeAndStopped(mHost)) {
        MR::startAction(mHost, "ChanceWaitEndSign");
        if (MR::isGreaterStep(this, waitEndTime + sStepChanceStartEndSign2)) {
            MR::setBckRate(mHost, sChanceStartEndSignAnimRate2);
        } else if (MR::isGreaterStep(this, waitEndTime + sStepChanceStartEndSign1)) {
            MR::setBckRate(mHost, sChanceStartEndSignAnimRate1);
        }
    }

    if (MR::isStep(this, waitEndTime)) {
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateChanceDamage() {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "ChanceDamage");
    }

    if (MR::isBckStopped(mHost)) {
        TombSpiderFunction::killThreadAttacherAll(mHost);
        mHost->mTranslation.z = mPosZ;
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateChanceEnd() {
    if (mInDemo) {
        return updateChanceEndDemo();
    } else {
        return updateChanceEndNoDemo();
    }
}

bool TombSpiderActionBase::updateChanceEndNoDemo() {
    if (MR::isFirstStep(this)) {
        MR::startAction(mHost, "ChanceEnd");

        TombSpiderFunction::getVitalSpotC(mHost)->endChance();
        TombSpiderFunction::getVitalSpotL(mHost)->endChance();
        TombSpiderFunction::getVitalSpotR(mHost)->endChance();

        TombSpiderFunction::invalidateVitalSpotSensor(mHost);
        MR::offSwitchA(mHost);
        TombSpiderFunction::appearThreadAttacherAll(mHost);
        
        MR::startSpiderThreadBattle();
    }

    if (MR::isBckStopped(mHost)) {
        TombSpiderFunction::validateMainPartsSensor(mHost);
        TombSpiderFunction::validateGlandSensor(mHost);
        return true;
    }

    return false;
}

bool TombSpiderActionBase::updateChanceEndDemo() {
    if (MR::isFirstStep(this)) {
        TombSpiderFunction::validateMainPartsSensor(mHost);
        TombSpiderFunction::validateGlandSensor(mHost);
        TombSpiderFunction::invalidateVitalSpotSensor(mHost);
        TombSpiderFunction::startTombSpiderDemo(mHost, "チャンス終了", "チャンス開始[トゥームスパイダー]");
        MR::offSwitchA(mHost);
        TombSpiderFunction::appearThreadAttacherAll(mHost);
        
        MR::startSpiderThreadBattle();
        MR::sendMsgToAllLiveActor(ACTMES_TOMB_SPIDER_DEMO_START, nullptr);
    }

    if (MR::isStep(this, sStepChanceEndAnim)) {
        MR::startAction(mHost, "ChanceEnd");
        TombSpiderFunction::getVitalSpotC(mHost)->endChance();
        TombSpiderFunction::getVitalSpotL(mHost)->endChance();
        TombSpiderFunction::getVitalSpotR(mHost)->endChance();
    }

    if (MR::isStep(this, sStepChanceEndDemo)) {
        mInDemo = false;
        TombSpiderFunction::endTombSpiderDemo(mHost, "チャンス終了", "チャンス開始[トゥームスパイダー]");
        return true;
    }

    return false;
}

bool TombSpiderActionBase::tryWaitChanceStartDemo(const Nerve* pNerve) {
    if (!mInDemo) {
        return false;
    }
    // inline? this string appears later than this
    MR::requestStartDemoMarioPuppetable(this, mHost, "チャンス開始", pNerve, nullptr);
    return true;
}

bool TombSpiderActionBase::tryWaitChanceEndDemo(const Nerve* pNerve) {
    if (!mInDemo) {
        return false;
    }
    // inline? this string appears later than this
    MR::requestStartDemoMarioPuppetable(this, mHost, "チャンス終了", pNerve, nullptr);
    return true;
}

void TombSpiderActionBase::startChanceDamage() {
    mEnergy--;
    MR::shakeCameraNormal();
    TombSpiderFunction::appearThreadAttacherAll(mHost);
    if (mEnergy <= 0) {
        MR::sendMsgToAllLiveActor(ACTMES_TOMB_SPIDER_DEMO_START, nullptr);
        MR::offSwitchA(mHost);
        TombSpiderFunction::appearThreadAttacherAll(mHost);
        
        MR::startSpiderThreadBattle();
    }
}