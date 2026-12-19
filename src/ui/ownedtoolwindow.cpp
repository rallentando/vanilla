#include "ownedtoolwindow.hpp"

#include "mainwindow.hpp"
#include "treebank.hpp"

void OwnedToolWindow::Prepare(QWidget &tool){
    tool.setWindowFlags(Qt::FramelessWindowHint | Qt::Tool);
    tool.setAttribute(Qt::WA_TranslucentBackground);
}

void OwnedToolWindow::MakeWindow(QWidget &tool, TreeBank *bank){
    const bool visible = tool.isVisible();
    tool.hide();
    tool.setAttribute(Qt::WA_TranslucentBackground);
    tool.setParent(bank ? bank->GetMainWindow() : nullptr, Qt::FramelessWindowHint | Qt::Tool);
    if(visible) tool.show();
}

void OwnedToolWindow::TakeOwner(QWidget &tool, TreeBank *bank){
    if(!tool.isWindow() || !bank) return;
    QWidget *win = bank->GetMainWindow();
    if(win && win->isVisible() && tool.parentWidget() != win) MakeWindow(tool, bank);
}

void OwnedToolWindow::Purge(QWidget &tool, TreeBank *bank){
    if(tool.isWindow()) return;
    if(tool.isHidden()) m_Pending = true;
    else MakeWindow(tool, bank);
}

void OwnedToolWindow::BeforeShow(QWidget &tool, TreeBank *bank){
    if(!m_Pending) return;
    m_Pending = false;
    const QRect at = tool.geometry();
    MakeWindow(tool, bank);
    tool.setGeometry(at);
}

void OwnedToolWindow::Join(QWidget &tool, TreeBank *bank){
    m_Pending = false;
    if(!tool.isWindow()) return;
    const bool visible = tool.isVisible();
    tool.setParent(bank);
    tool.setVisible(visible);
}
