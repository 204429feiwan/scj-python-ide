#ifndef PROJECTEXPLORER_H
#define PROJECTEXPLORER_H

#include <QWidget>

class QFileSystemModel;
class QLabel;
class QTreeView;

class ProjectExplorer : public QWidget
{
    Q_OBJECT

public:
    explicit ProjectExplorer(QWidget *parent = nullptr);

    void setWorkspacePath(const QString &path);
    void clearWorkspace();
    void revealFile(const QString &filePath);

    QString workspacePath() const { return m_workspacePath; }
    bool hasWorkspace() const { return !m_workspacePath.isEmpty(); }

signals:
    void fileOpenRequested(const QString &filePath);

private:
    void applyProjectTreeStyle();
    void onActivated(const QModelIndex &index);
    void updateTitle();

    QLabel *m_titleLabel = nullptr;
    QTreeView *m_treeView = nullptr;
    QFileSystemModel *m_model = nullptr;
    QString m_workspacePath;
};

#endif // PROJECTEXPLORER_H
