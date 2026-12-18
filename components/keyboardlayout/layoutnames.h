#pragma once

#include <QMetaType>
#include <QString>
#include <qqmlregistration.h>

class LayoutNames
{
    Q_GADGET
    QML_VALUE_TYPE(layoutNames)

    Q_PROPERTY(QString shortName MEMBER shortName)
    Q_PROPERTY(QString displayName MEMBER displayName)
    Q_PROPERTY(QString longName MEMBER longName)

public:
    QString shortName;
    QString displayName;
    QString longName;
};
