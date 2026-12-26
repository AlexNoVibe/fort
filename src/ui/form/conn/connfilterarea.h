#ifndef CONNFILTERAREA_H
#define CONNFILTERAREA_H

#include <array>

#include <util/conf/connlistfilter.h>

#include "connbasefilterarea.h"

QT_FORWARD_DECLARE_CLASS(QVBoxLayout)

class LabelSpinCombo;

class ConnFilterArea : public ConnBaseFilterArea
{
    Q_OBJECT

public:
    explicit ConnFilterArea(QWidget *parent = nullptr);

    int connsLimit() const;

    const ConnListFilter &filter() const { return m_filter; }

    bool hideNoGroup() const { return m_hideNoGroup; }
    quint32 hiddenGroups() const { return m_hiddenGroups; }
    void setGroupFilter(quint32 hiddenGroups, bool hideNoGroup);
    void hideGroupFilter();

    void retranslateUi() override;

signals:
    void connsLimitChanged(); // by the user's edits only
    void groupFilterChanged();

protected:
    bool updateFilter() override;

    bool isMenuFiltered() const override;
    void resetMenuFilters() override;

private:
    void setupUi();
    void setupConnsLimit();
    void setupCheckBoxes();
    void setupActionMenu();
    void setupGroupsMenu();

    void updateGroupsMenu();
    void updateGroupsButton();
    QStringList hiddenGroupNames() const;
    void onGroupRemoved(quint8 groupId);
    void onGroupFilterEdited();

    // The Filters button's menu's check boxes of the flags
    std::array<QCheckBox *, 2> menuFlagBoxes() const;

private:
    bool m_hideNoGroup = false;

    quint32 m_hiddenGroups = 0;

    ConnListFilter m_filter;

    LabelSpinCombo *m_lscConnsLimit = nullptr;
    QCheckBox *m_cbAlerted = nullptr;
    QCheckBox *m_cbTerminated = nullptr;
    FlagMenu *m_actionMenu = nullptr;
    QCheckBox *m_cbNoGroup = nullptr;
    QVBoxLayout *m_groupsListLayout = nullptr;
    QMenu *m_groupsMenu = nullptr;
    QToolButton *m_btGroups = nullptr;
};

#endif // CONNFILTERAREA_H
