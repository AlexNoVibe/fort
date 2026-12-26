#include "connfilterarea.h"

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>

#include <conf/confgroupmanager.h>
#include <form/controls/controlutil.h>
#include <form/controls/labelspincombo.h>
#include <form/controls/menuutil.h>
#include <fortglobal.h>
#include <model/connlistmodel.h>
#include <model/grouplistmodel.h>
#include <util/conf/confutil.h>
#include <util/iconcache.h>
#include <util/iconutil.h>
#include <util/net/actionrange.h>

#include "flagmenu.h"

using namespace Fort;

namespace {

inline constexpr int connsLimitMax = 9999;

inline constexpr std::array connsLimitValues = { 50, 0, 100, 500, 1000, 5000 };

}

ConnFilterArea::ConnFilterArea(QWidget *parent) : ConnBaseFilterArea(parent)
{
    setupUi();
}

int ConnFilterArea::connsLimit() const
{
    return m_lscConnsLimit->spinBox()->value();
}

void ConnFilterArea::setGroupFilter(quint32 hiddenGroups, bool hideNoGroup)
{
    m_hiddenGroups = hiddenGroups;
    m_hideNoGroup = hideNoGroup;

    updateFilter();
    updateGroupsButton();
}

void ConnFilterArea::hideGroupFilter()
{
    m_btGroups->hide();
}

void ConnFilterArea::retranslateUi()
{
    ConnBaseFilterArea::retranslateUi();

    const QString allText = tr("All");

    m_lscConnsLimit->label()->setText(tr("Last connections:"));
    m_lscConnsLimit->spinBox()->setSpecialValueText(allText);
    m_lscConnsLimit->setNames({ tr("Custom"), allText, "100", "500", "1K", "5K" });

    m_cbAlerted->setText(tr("Alerted"));
    m_cbTerminated->setText(ConnListModel::terminatedText());

    MenuUtil::setSelectMenuTexts(m_actionMenu, ConnListModel::columnName(ConnListColumn::Action),
            { allText, ConnListModel::actionText(/*blocked=*/false),
                    ConnListModel::actionText(/*blocked=*/true) });

    m_cbNoGroup->setText(tr("No Group"));
    updateGroupsButton();
}

void ConnFilterArea::setupUi()
{
    setupConnsLimit();
    setupCheckBoxes();

    setupFilterButton(
            { m_lscConnsLimit, ControlUtil::createHSeparator(), m_cbAlerted, m_cbTerminated });

    setupActionMenu();
    setupDirectionMenu();
    setupGroupsMenu();

    auto layout = ControlUtil::createHLayoutByWidgets(
            { filterButton(), ControlUtil::createMenuToolButton(m_actionMenu),
                    ControlUtil::createMenuToolButton(directionMenu()), m_btGroups },
            /*margin=*/0);

    this->setLayout(layout);

    updateFilterIcon();
}

void ConnFilterArea::setupConnsLimit()
{
    const auto connsLimitList = SpinCombo::makeValuesList(connsLimitValues);
    m_lscConnsLimit = ControlUtil::createSpinCombo({ /*all*/ 0, 0, connsLimitMax }, connsLimitList,
            {}, [&](int /*value*/) { emit connsLimitChanged(); });
    m_lscConnsLimit->setObjectName("lscConnsLimit");
    m_lscConnsLimit->spinBox()->setFixedWidth(60);
    m_lscConnsLimit->comboBox()->setFixedWidth(60);
}

void ConnFilterArea::setupCheckBoxes()
{
    const auto onClicked = [&] { onFilterEdited(); };

    m_cbAlerted =
            ControlUtil::createCheckStateBox(":/icons/error.png", Qt::PartiallyChecked, onClicked);
    m_cbAlerted->setObjectName("cbAlerted");

    m_cbTerminated =
            ControlUtil::createCheckStateBox(":/icons/script.png", Qt::PartiallyChecked, onClicked);
    m_cbTerminated->setObjectName("cbTerminated");
}

void ConnFilterArea::setupActionMenu()
{
    m_actionMenu =
            new FlagMenu({ ConnListModel::columnIconPath(ConnListColumn::Action),
                                 ActionRange::actionTypeIconPath(FORT_RULE_FILTER_ACTION_ALLOW),
                                 ActionRange::actionTypeIconPath(FORT_RULE_FILTER_ACTION_BLOCK) },
                    this);
    m_actionMenu->setObjectName("actionMenu");

    connect(m_actionMenu, &FlagMenu::edited, this, &ConnFilterArea::onFilterEdited);
}

void ConnFilterArea::setupGroupsMenu()
{
    m_cbNoGroup = ControlUtil::createCheckBox();
    m_cbNoGroup->setObjectName("cbNoGroup");
    m_cbNoGroup->setChecked(true);
    connect(m_cbNoGroup, &QCheckBox::clicked, this, [&] {
        m_hideNoGroup = !m_cbNoGroup->isChecked();
        onGroupFilterEdited();
    });

    m_groupsListLayout = new QVBoxLayout();
    m_groupsListLayout->setContentsMargins(0, 0, 0, 0);

    auto menuLayout = new QVBoxLayout();
    menuLayout->addWidget(m_cbNoGroup);
    menuLayout->addLayout(m_groupsListLayout);

    m_groupsMenu = MenuUtil::createMenuByLayout(menuLayout, this);
    m_groupsMenu->setObjectName("groupsMenu");

    m_btGroups = new QToolButton();
    m_btGroups->setObjectName("btGroups");
    ControlUtil::setToolButtonFlat(m_btGroups);
    m_btGroups->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_btGroups->setPopupMode(QToolButton::InstantPopup);
    m_btGroups->setMenu(m_groupsMenu);

    connect(m_groupsMenu, &QMenu::aboutToShow, this, &ConnFilterArea::updateGroupsMenu);
    connect(confGroupManager(), &ConfGroupManager::groupRemoved, this,
            &ConnFilterArea::onGroupRemoved);
    connect(confGroupManager(), &ConfGroupManager::groupUpdated, this,
            &ConnFilterArea::updateGroupsButton);
}

void ConnFilterArea::updateGroupsMenu()
{
    m_cbNoGroup->setChecked(!m_hideNoGroup);

    ControlUtil::clearLayout(m_groupsListLayout);

    const auto groupsModel = groupListModel();
    const int count = qMin(groupsModel->rowCount(), ConfUtil::groupMaxCount());

    for (int row = 0; row < count; ++row) {
        const auto &groupRow = groupsModel->groupRowAt(row);
        const quint32 bit = (quint32(1) << (groupRow.groupId - 1));

        auto cb = new QCheckBox(GroupListModel::menuLabel(groupRow), m_groupsMenu);
        cb->setChecked((m_hiddenGroups & bit) == 0);

        connect(cb, &QCheckBox::clicked, this, [this, cb, bit] {
            m_hiddenGroups = cb->isChecked() ? (m_hiddenGroups & ~bit) : (m_hiddenGroups | bit);
            onGroupFilterEdited();
        });

        m_groupsListLayout->addWidget(cb);
    }
}

void ConnFilterArea::updateGroupsButton()
{
    const QStringList hiddenNames = hiddenGroupNames();
    const int hiddenCount = hiddenNames.size();

    if (hiddenCount == 0) {
        m_btGroups->setIcon(IconCache::icon(":/icons/application_double.png"));
        m_btGroups->setText(QString());
        m_btGroups->setToolTip(tr("Filter by Groups"));
        return;
    }

    m_btGroups->setIcon(
            IconUtil::overlayIcon(":/icons/application_double.png", ":/icons/deny.png"));
    m_btGroups->setText(tr("%1 off").arg(hiddenCount));
    m_btGroups->setToolTip(tr("Hidden groups: %1").arg(hiddenNames.join(", ")));
}

QStringList ConnFilterArea::hiddenGroupNames() const
{
    QStringList names;

    if (m_hideNoGroup) {
        names << tr("No Group");
    }

    if (m_hiddenGroups != 0) {
        names << confGroupManager()->groupNamesByMask(m_hiddenGroups);
    }

    return names;
}

void ConnFilterArea::onGroupRemoved(quint8 groupId)
{
    if (groupId == 0 || groupId > ConfUtil::groupMaxCount())
        return;

    const quint32 bit = (quint32(1) << (groupId - 1));
    if ((m_hiddenGroups & bit) == 0)
        return;

    m_hiddenGroups &= ~bit;
    onGroupFilterEdited();
}

void ConnFilterArea::onGroupFilterEdited()
{
    updateGroupsButton();
    onFilterEdited();

    emit groupFilterChanged();
}

std::array<QCheckBox *, 2> ConnFilterArea::menuFlagBoxes() const
{
    return { m_cbAlerted, m_cbTerminated };
}

bool ConnFilterArea::updateFilter()
{
    ConnListFilter filter;
    filter.setFilterValue(ConnListFilter::FilterBlocked, m_actionMenu->checkState());
    filter.setFilterValue(ConnListFilter::FilterInbound, directionMenu()->checkState());
    filter.setHideNoGroup(m_hideNoGroup);
    filter.setHiddenGroups(m_hiddenGroups);
    filter.setApp(checkedApp());
    filter.setFilterValue(ConnListFilter::FilterAlerted, m_cbAlerted->checkState());
    filter.setFilterValue(ConnListFilter::FilterTerminated, m_cbTerminated->checkState());

    if (m_filter == filter)
        return false;

    m_filter = filter;

    return true;
}

bool ConnFilterArea::isMenuFiltered() const
{
    return ConnBaseFilterArea::isMenuFiltered()
            || std::ranges::any_of(menuFlagBoxes(),
                    [](QCheckBox *cb) { return cb->checkState() != Qt::PartiallyChecked; });
}

void ConnFilterArea::resetMenuFilters()
{
    ConnBaseFilterArea::resetMenuFilters();

    for (auto cb : menuFlagBoxes()) {
        cb->setCheckState(Qt::PartiallyChecked);
    }
}
