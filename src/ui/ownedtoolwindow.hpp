#ifndef OWNEDTOOLWINDOW_HPP
#define OWNEDTOOLWINDOW_HPP

#include <QWidget>

class TreeBank;

class OwnedToolWindow {
public:
    static void Prepare(QWidget &tool);
    static void MakeWindow(QWidget &tool, TreeBank *bank);
    static void TakeOwner(QWidget &tool, TreeBank *bank);

    bool IsPurged(const QWidget &tool) const { return tool.isWindow() || m_Pending;}
    bool IsPending() const { return m_Pending;}
    void Purge(QWidget &tool, TreeBank *bank);
    void BeforeShow(QWidget &tool, TreeBank *bank);
    void Join(QWidget &tool, TreeBank *bank);

private:
    bool m_Pending = false;
};

#endif
