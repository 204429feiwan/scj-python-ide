#ifndef WORKSPACEMANAGER_H
#define WORKSPACEMANAGER_H

#include <QString>

class WorkspaceManager
{
public:
    static WorkspaceManager &instance();

    void load();
    void save();

    QString workspacePath() const;
    bool hasWorkspace() const;

    bool setWorkspace(const QString &path);
    void clear();

    static bool isValidWorkspacePath(const QString &path);
    static bool isForbiddenPath(const QString &path);
    static QString suggestedOpenLocation();

private:
    WorkspaceManager() = default;

    QString m_workspacePath;
    bool m_loaded = false;
};

#endif // WORKSPACEMANAGER_H
