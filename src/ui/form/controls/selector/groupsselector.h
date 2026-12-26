#ifndef GROUPSSELECTOR_H
#define GROUPSSELECTOR_H

#include "maskselector.h"

class GroupsSelector : public MaskSelector
{
    Q_OBJECT

public:
    explicit GroupsSelector(QWidget *parent = nullptr);

    void enableNoGroupItem() { setZeroItemEnabled(true); }

    bool isNoGroupChecked() const { return isZeroItemChecked(); }
    void setNoGroupChecked(bool checked) { setZeroItemChecked(checked); }

    void retranslateUi() override;

protected:
    QString titleText() const override;
    QString zeroItemText() const override;
    MaskSelectorItem itemAt(int row) const override;
};

#endif // GROUPSSELECTOR_H
