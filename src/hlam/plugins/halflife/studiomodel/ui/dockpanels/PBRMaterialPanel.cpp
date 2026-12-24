#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGroupBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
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
namespace
{
QString MdlJsonPath(const QString& modelPath)
{
    // A model named example.mdl uses example.mdl.json.
    return modelPath + QStringLiteral(".json");
}

QString LegacyPbrJsonPath(const QString& modelPath)
{
    return modelPath + QStringLiteral(".pbr.json");
}

QJsonObject ReadFirstMaterial(const QJsonObject& root)
{
    const auto materials = root.value(QStringLiteral("materials")).toArray();
    if (materials.isEmpty() || !materials.first().isObject())
        return {};
    return materials.first().toObject();
}
}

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
    addMap(QStringLiteral("roughness"), tr("Roughness"));
    addMap(QStringLiteral("metallic"), tr("Metallic"));
    addMap(QStringLiteral("ao"), tr("Ambient Occlusion"));
    addMap(QStringLiteral("emissive"), tr("Emissive"));

    auto flagsBox = new QGroupBox(tr("Material Flags"), this);
    auto flagsLayout = new QVBoxLayout(flagsBox);
    const auto addFlag = [this, flagsLayout, flagsBox](const QString& key, const QString& label)
    {
        auto flag = new QCheckBox(label, flagsBox);
        _flags.insert(key, flag);
        flagsLayout->addWidget(flag);
    };
    addFlag(QStringLiteral("useAlbedoMap"), tr("Use Albedo Map"));
    addFlag(QStringLiteral("useNormalMap"), tr("Use Normal Map"));
    addFlag(QStringLiteral("useRoughnessMap"), tr("Use Roughness Map"));
    addFlag(QStringLiteral("useMetallicMap"), tr("Use Metallic Map"));
    addFlag(QStringLiteral("useAOMap"), tr("Use Ambient Occlusion"));
    addFlag(QStringLiteral("useEmissiveMap"), tr("Use Emissive Map"));
    addFlag(QStringLiteral("doubleSided"), tr("Double-Sided"));
    addFlag(QStringLiteral("alphaTest"), tr("Alpha Test"));
    root->addWidget(flagsBox);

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
    auto save = new QPushButton(tr("Save .mdl.json"), this);
    auto savePbr = new QPushButton(tr("Save .mdl.pbr.json"), this);
    root->addWidget(save);
    root->addWidget(savePbr);
    _status = new QLabel(this);
    root->addWidget(_status);
    root->addStretch();

    connect(save, &QPushButton::clicked, this, [this] { SaveMaterialToPath(QStringLiteral(".json")); });
    connect(savePbr, &QPushButton::clicked, this, [this] { SaveMaterialToPath(QStringLiteral(".pbr.json")); });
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
    for (auto it = _flags.begin(); it != _flags.end(); ++it)
        it.value()->setChecked(false);

    const QString mdlJsonPath = MdlJsonPath(_asset->GetFileName());
    const QString legacyPath = LegacyPbrJsonPath(_asset->GetFileName());
    QString path = mdlJsonPath;
    bool legacy = false;

    if (!QFile::exists(path))
    {
        if (!QFile::exists(legacyPath))
        {
            _status->setText(tr("No material sidecar yet. Save to create %1").arg(path));
            return;
        }
        path = legacyPath;
        legacy = true;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        _status->setText(tr("Could not read material: %1").arg(file.errorString()));
        return;
    }

    QJsonParseError error{};
    const auto document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
    {
        _status->setText(tr("Invalid material JSON: %1").arg(error.errorString()));
        return;
    }

    const auto root = document.object();
    // The .mdl.pbr.json filename can contain either the historical flat
    // layout or the current versioned xash3d_mdl v1 document.
    const bool legacyFlat = legacy && root.value(QStringLiteral("format")).toString().isEmpty();
    const auto material = legacyFlat ? root : ReadFirstMaterial(root);
    const auto textures = legacyFlat ? root : material.value(QStringLiteral("textures")).toObject();
    const auto values = legacyFlat ? root : material.value(QStringLiteral("values")).toObject();
    const auto flags = legacyFlat ? root : material.value(QStringLiteral("flags")).toObject();

    const QMap<QString, QString> textureKeys{
        {QStringLiteral("albedo"), QStringLiteral("albedo")},
        {QStringLiteral("normal"), QStringLiteral("normal")},
        {QStringLiteral("roughness"), legacyFlat ? QStringLiteral("roughnessMap") : QStringLiteral("roughness")},
        {QStringLiteral("metallic"), legacyFlat ? QStringLiteral("metallicMap") : QStringLiteral("metallic")},
        {QStringLiteral("ao"), legacyFlat ? QStringLiteral("ambientOcclusion") : QStringLiteral("ao")},
        {QStringLiteral("emissive"), legacyFlat ? QStringLiteral("emission") : QStringLiteral("emissive")}
    };
    for (auto it = _maps.begin(); it != _maps.end(); ++it)
        it.value()->setText(textures.value(textureKeys.value(it.key())).toString());

    _roughness->setValue(values.value(QStringLiteral("roughness"),
        legacyFlat ? root.value(QStringLiteral("roughness")) : QJsonValue(0.5)).toDouble(0.5));
    _metallic->setValue(values.value(QStringLiteral("metallic"),
        legacyFlat ? root.value(QStringLiteral("metallic")) : QJsonValue(0.0)).toDouble(0.0));

    const QMap<QString, QString> oldFlagKeys{
        {QStringLiteral("useAOMap"), QStringLiteral("useAmbientOcclusion")},
        {QStringLiteral("useEmissiveMap"), QStringLiteral("useEmission")}
    };
    for (auto it = _flags.begin(); it != _flags.end(); ++it)
    {
        const auto oldKey = oldFlagKeys.value(it.key(), it.key());
        const QMap<QString, QString> flagToTexture{
            {QStringLiteral("useAlbedoMap"), QStringLiteral("albedo")},
            {QStringLiteral("useNormalMap"), QStringLiteral("normal")},
            {QStringLiteral("useRoughnessMap"), QStringLiteral("roughness")},
            {QStringLiteral("useMetallicMap"), QStringLiteral("metallic")},
            {QStringLiteral("useAOMap"), QStringLiteral("ao")},
            {QStringLiteral("useEmissiveMap"), QStringLiteral("emissive")}
        };
        const auto mapPath = _maps.value(flagToTexture.value(it.key()));
        const bool defaultEnabled = mapPath && !mapPath->text().isEmpty();
        it.value()->setChecked(flags.value(it.key(),
            legacyFlat ? root.value(oldKey) : QJsonValue(defaultEnabled)).toBool(defaultEnabled));
    }

    _status->setText(legacyFlat
        ? tr("Loaded historical flat .mdl.pbr.json material.")
        : tr("Loaded versioned material sidecar: %1").arg(path));
}

void PBRMaterialPanel::SaveMaterialToPath(const QString& suffix)
{
    if (!_asset || _asset->GetFileName().isEmpty())
        return;

    QJsonObject textures;
    for (auto it = _maps.begin(); it != _maps.end(); ++it)
        textures.insert(it.key(), it.value()->text());

    QJsonObject values;
    values.insert(QStringLiteral("roughness"), _roughness->value());
    values.insert(QStringLiteral("metallic"), _metallic->value());

    QJsonObject flags;
    for (auto it = _flags.begin(); it != _flags.end(); ++it)
        flags.insert(it.key(), it.value()->isChecked());

    QJsonObject material;
    material.insert(QStringLiteral("name"), QStringLiteral("default"));
    material.insert(QStringLiteral("shader"), QStringLiteral("pbr"));
    material.insert(QStringLiteral("textures"), textures);
    material.insert(QStringLiteral("values"), values);
    material.insert(QStringLiteral("flags"), flags);

    QJsonArray materials;
    materials.append(material);

    QJsonObject object;
    object.insert(QStringLiteral("format"), QStringLiteral("xash3d_mdl"));
    object.insert(QStringLiteral("version"), 1);
    object.insert(QStringLiteral("model"), QFileInfo(_asset->GetFileName()).fileName());
    object.insert(QStringLiteral("materials"), materials);

    const QString path = _asset->GetFileName() + suffix;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        _status->setText(tr("Could not save MDL JSON material: %1").arg(file.errorString()));
        return;
    }
    file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    _status->setText(tr("Saved material sidecar: %1").arg(path));
}
}
