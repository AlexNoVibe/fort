#include "programscontroller.h"

#include <conf/confappmanager.h>
#include <fortglobal.h>
#include <manager/windowmanager.h>
#include <model/applistmodel.h>
#include <task/taskinfoapppurger.h>
#include <task/taskmanager.h>
#include <util/conf/confutil.h>

using namespace Fort;

namespace {

void showErrorMessage(const QString &errorMessage)
{
    windowManager()->showErrorBox(errorMessage, ProgramsController::tr("App Configuration Error"));
}

}

ProgramsController::ProgramsController(QObject *parent) :
    BaseController(parent), m_appListModel(new AppListModel(this))
{
}

void ProgramsController::initialize()
{
    appListModel()->initialize();
}

void ProgramsController::updateAppsBlocked(const QVector<qint64> &appIdList, App::Action action)
{
    if (!confAppManager()->updateAppsBlocked(appIdList, action)) {
        showErrorMessage(tr("Cannot update program's state"));
    }
}

void ProgramsController::updateAppsTimer(const QVector<qint64> &appIdList, int minutes)
{
    if (!confAppManager()->updateAppsTimer(appIdList, minutes)) {
        showErrorMessage(tr("Cannot update program's state"));
    }
}

void ProgramsController::updateAppsGroup(
        const QVector<qint64> &appIdList, quint8 groupId, bool enabled)
{
    if (groupId == 0 || groupId > ConfUtil::groupMaxCount())
        return;

    const quint32 groupBit = (quint32(1) << (groupId - 1));

    for (const qint64 appId : appIdList) {
        App app = confAppManager()->appById(appId);
        if (!app.isValid())
            continue;

        const quint32 newGroups = enabled ? (app.groups | groupBit) : (app.groups & ~groupBit);
        if (newGroups == app.groups)
            continue;

        app.groups = newGroups;
        if (!confAppManager()->updateApp(app)) {
            showErrorMessage(tr("Cannot update program's state"));
            return;
        }
    }
}

void ProgramsController::addAppsRule(const QVector<qint64> &appIdList, quint16 ruleId)
{
    bool limitReached = false;

    for (const qint64 appId : appIdList) {
        App app = confAppManager()->appById(appId);
        if (!app.isValid() || app.ruleSet.contains(ruleId))
            continue;

        if (app.ruleSet.size() >= ConfUtil::ruleSetMaxCount()) {
            limitReached = true;
            continue;
        }

        app.ruleSet.append(ruleId);
        if (!confAppManager()->updateApp(app)) {
            showErrorMessage(tr("Cannot update program's state"));
            return;
        }
    }

    if (limitReached) {
        showErrorMessage(tr("Cannot add rule: maximum count reached"));
    }
}

void ProgramsController::updateAppsProxy(const QVector<qint64> &appIdList, quint8 proxyId)
{
    for (const qint64 appId : appIdList) {
        App app = confAppManager()->appById(appId);
        if (!app.isValid() || app.proxyId == proxyId)
            continue;

        app.proxyId = proxyId;
        if (!confAppManager()->updateApp(app)) {
            showErrorMessage(tr("Cannot update program's state"));
            return;
        }
    }
}

void ProgramsController::deleteApps(const QVector<qint64> &appIdList)
{
    if (!confAppManager()->deleteApps(appIdList)) {
        showErrorMessage(tr("Cannot delete program"));
    }
}

void ProgramsController::deleteAlertedApps()
{
    confAppManager()->deleteAlertedApps();
}

void ProgramsController::clearAlerts()
{
    confAppManager()->clearAlerts();
}

void ProgramsController::purgeApps()
{
    taskManager()->runTask(TaskInfo::AppPurger);
}
