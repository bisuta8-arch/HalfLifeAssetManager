#pragma once

#include <QMap>
#include <QString>
#include <QWidget>

#include "ui/DockableWidget.hpp"

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;

namespace studiomodel
{
class StudioModelAsset;
class StudioModelAssetProvider;

/**
 * Edits non-destructive PBR material metadata stored next to a GoldSrc model.
 * The sidecar keeps modern material maps out of the legacy MDL file.
 */
class PBRMaterialPanel final : public DockableWidget
{
public:
    explicit PBRMaterialPanel(StudioModelAssetProvider* provider);

private:
    void OnAssetChanged(StudioModelAsset* asset);
    void LoadMaterial();
    void SaveMaterialToPath(const QString& suffix);

    StudioModelAssetProvider* const _provider;
    StudioModelAsset* _asset{};
    QMap<QString, QLineEdit*> _maps;
    QMap<QString, QCheckBox*> _flags;
    QDoubleSpinBox* _roughness{};
    QDoubleSpinBox* _metallic{};
    QLabel* _status{};
};
}
