#include "ProjectExplorer.h"

#include <QDir>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QLabel>
#include <QSize>
#include <QTreeView>
#include <QVBoxLayout>

namespace {

void hideExplorerColumns(QTreeView *treeView)
{
    treeView->setColumnHidden(0, false);
    for (int column = 1; column <= 3; ++column) {
        treeView->setColumnHidden(column, true);
    }

    if (QHeaderView *header = treeView->header()) {
        header->hide();
        header->setStretchLastSection(false);
        header->setSortIndicatorShown(false);
        header->setSectionsClickable(false);
        header->setSectionResizeMode(0, QHeaderView::Stretch);
        for (int column = 1; column <= 3; ++column) {
            header->hideSection(column);
            header->setSectionResizeMode(column, QHeaderView::Fixed);
            header->resizeSection(column, 0);
        }
    }
}

} // namespace

ProjectExplorer::ProjectExplorer(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("projectExplorer"));

    m_titleLabel = new QLabel(QStringLiteral("工作区（未打开）"), this);
    m_titleLabel->setObjectName(QStringLiteral("panelTitle"));

    m_model = new QFileSystemModel(this);
    m_model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::AllDirs);
    m_model->setReadOnly(true);

    m_treeView = new QTreeView(this);
    m_treeView->setObjectName(QStringLiteral("projectTreeView"));
    m_treeView->setModel(m_model);
    applyProjectTreeStyle();

    connect(m_treeView, &QTreeView::activated, this, &ProjectExplorer::onActivated);
    connect(m_treeView, &QTreeView::doubleClicked, this, &ProjectExplorer::onActivated);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(4);
    layout->addWidget(m_titleLabel);
    layout->addWidget(m_treeView, 1);

    clearWorkspace();
}

void ProjectExplorer::applyProjectTreeStyle()
{
    m_treeView->setHeaderHidden(true);
    m_treeView->setRootIsDecorated(true);
    m_treeView->setAnimated(false);
    m_treeView->setSortingEnabled(false);
    m_treeView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_treeView->setUniformRowHeights(true);
    m_treeView->setIndentation(12);
    m_treeView->setIconSize(QSize(16, 16));
    m_treeView->setTextElideMode(Qt::ElideMiddle);
    m_treeView->setAllColumnsShowFocus(false);
    m_treeView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_treeView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_treeView->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_treeView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);

    hideExplorerColumns(m_treeView);
}

void ProjectExplorer::setWorkspacePath(const QString &path)
{
    if (path.isEmpty()) {
        clearWorkspace();
        return;
    }

    const QString normalized = QDir(path).absolutePath();
    m_workspacePath = normalized;

    m_model->setRootPath(normalized);
    const QModelIndex rootIndex = m_model->index(normalized);
    m_treeView->setRootIndex(rootIndex);
    m_treeView->expandToDepth(0);

    hideExplorerColumns(m_treeView);
    updateTitle();
}

void ProjectExplorer::clearWorkspace()
{
    m_workspacePath.clear();
    m_treeView->setRootIndex(QModelIndex());
    updateTitle();
}

void ProjectExplorer::revealFile(const QString &filePath)
{
    if (m_workspacePath.isEmpty() || filePath.isEmpty()) {
        return;
    }

    const QString absolutePath = QFileInfo(filePath).absoluteFilePath();
    if (!absolutePath.startsWith(m_workspacePath, Qt::CaseInsensitive)) {
        return;
    }

    const QModelIndex fileIndex = m_model->index(absolutePath).siblingAtColumn(0);
    if (!fileIndex.isValid()) {
        return;
    }

    QModelIndex parent = fileIndex.parent();
    while (parent.isValid()) {
        m_treeView->expand(parent);
        parent = parent.parent();
    }

    m_treeView->setCurrentIndex(fileIndex);
    m_treeView->scrollTo(fileIndex, QAbstractItemView::PositionAtCenter);
}

void ProjectExplorer::updateTitle()
{
    if (m_workspacePath.isEmpty()) {
        m_titleLabel->setText(QStringLiteral("工作区（未打开）"));
        return;
    }

    m_titleLabel->setText(
        QStringLiteral("工作区 — %1").arg(QFileInfo(m_workspacePath).fileName()));
}

void ProjectExplorer::onActivated(const QModelIndex &index)
{
    if (!index.isValid()) {
        return;
    }

    const QModelIndex nameIndex = index.siblingAtColumn(0);
    const QString filePath = m_model->filePath(nameIndex);
    const QFileInfo info(filePath);
    if (info.isFile() && info.suffix().compare(QStringLiteral("py"), Qt::CaseInsensitive) == 0) {
        emit fileOpenRequested(filePath);
    }
}
