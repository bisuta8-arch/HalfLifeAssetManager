#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "plugins/halflife/studiomodel/StudioModelAsset.hpp"
#include "plugins/halflife/studiomodel/StudioModelAssetProvider.hpp"
#include "plugins/halflife/studiomodel/ui/dockpanels/PBRMaterialPanel.hpp"

namespace studiomodel
{
PBRMaterialPanel::PBRMaterialPanel(StudioModelAssetProvider* provider)
    : _provider(provider)
{
    auto root = new QVBoxLayout(this);
    auto form = new QFormLayout();

    const auto addMap = [this, form](const QString& key, const QString& label)
    {
        auto row = new QWidget(this);
        auto layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        auto edit = new QLineEdit(row);
        auto browse = new QPushButton(tr("Browse…"), row);
        layout->addWidget(edit, 1);
        layout->addWidget(browse);
        form->addRow(label, row);
        _maps.insert(key, edit);

        connect(browse, &QPushButton::clicked, this, [this, edit, label]
        {
            const auto file = QFileDialog::getOpenFileName(this, tr("Select %1 map").arg(label),
                edit->text(), tr("Images (*.png *.tga *.bmp *.jpg *.jpeg *.tif *.tiff);;All files (*.*)"));
            if (!file.isEmpty())
                edit->setText(file);
        });
    };

    addMap(QStringLiteral("albedo"), tr("Albedo / Base Color"));
    addMap(QStringLiteral("normal"), tr("Normal"));
    addMap(QStringLiteral("roughnessMap"), tr("Roughness Map"));
    addMap(QStringLiteral("metallicMap"), tr("Metallic Map"));
    addMap(QStringLiteral("ambientOcclusion"), tr("Ambient Occlusion"));
    addMap(QStringLiteral("emission"), tr("Emission"));

    _roughness = new QDoubleSpinBox(this);
    _roughness->setRange(0.0, 1.0);
    _roughness->setSingleStep(0.05);
    _roughness->setValue(0.5);
    _roughness->setToolTip(tr("0 = smooth, 1 = rough"));
    form->addRow(tr("Roughness"), _roughness);

    _metallic = new QDoubleSpinBox(this);
    _metallic->setRange(0.0, 1.0);
    _metallic->setSingleStep(0.05);
    _metallic->setValue(0.0);
    form->addRow(tr("Metallic"), _metallic);

    root->addLayout(form);
    auto save = new QPushButton(tr("Save PBR Material"), this);
    root->addWidget(save);
    _status = new QLabel(this);
    root->addWidget(_status);
    root->addStretch();

    connect(save, &QPushButton::clicked, this, &PBRMaterialPanel::SaveMaterial);
    connect(_provider, &StudioModelAssetProvider::AssetChanged, this, &PBRMaterialPanel::OnAssetChanged);
    OnAssetChanged(_provider->GetDummyAsset());
}

void PBRMaterialPanel::OnAssetChanged(StudioModelAsset* asset)
{
    _asset = asset;
    const bool validAsset = _asset && !_asset->GetFileName().isEmpty();
    setEnabled(validAsset);
    if (validAsset)
        LoadMaterial();
    else
        _status->setText(tr("Open a model to edit its PBR material."));
}

void PBRMaterialPanel::LoadMaterial()
{
    for (auto it = _maps.begin(); it != _maps.end(); ++it)
        it.value()->clear();
    _roughness->setValue(0.5);
    _metallic->setValue(0.0);

    const QString path = _asset->GetFileName() + QStringLiteral(".pbr.json");
    QFile file(path);
    if (!file.exists())
    {
        _status->setText(tr("No PBR sidecar yet. Save to create %1").arg(path));
        return;
    }
    if (!file.open(QIODevice::ReadOnly))
    {
        _status->setText(tr("Could not read PBR material: %1").arg(file.errorString()));
        return;
    }

    QJsonParseError error{};
    const auto document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
    {
        _status->setText(tr("Invalid PBR material JSON: %1").arg(error.errorString()));
        return;
    }

    const auto object = document.object();
    for (auto it = _maps.begin(); it != _maps.end(); ++it)
        it.value()->setText(object.value(it.key()).toString());
    _roughness->setValue(object.value(QStringLiteral("roughness")).toDouble(0.5));
    _metallic->setValue(object.value(QStringLiteral("metallic")).toDouble(0.0));
    _status->setText(tr("Loaded PBR material: %1").arg(path));
}

void PBRMaterialPanel::SaveMaterial()
{
    if (!_asset || _asset->GetFileName().isEmpty())
        return;

    QJsonObject object;
    object.insert(QStringLiteral("schema"), QStringLiteral("hlam-pbr-material"));
    object.insert(QStringLiteral("version"), 1);
    for (auto it = _maps.begin(); it != _maps.end(); ++it)
        object.insert(it.key(), it.value()->text());
    object.insert(QStringLiteral("roughness"), _roughness->value());
    object.insert(QStringLiteral("metallic"), _metallic->value());

    const QString path = _asset->GetFileName() + QStringLiteral(".pbr.json");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        _status->setText(tr("Could not save PBR material: %1").arg(file.errorString()));
        return;
    }
    file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    _status->setText(tr("Saved PBR material: %1").arg(path));
}
}
