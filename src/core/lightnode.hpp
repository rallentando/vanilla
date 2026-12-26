#ifndef LIGHTNODE_HPP
#define LIGHTNODE_HPP

#include "switch.hpp"
#include "const.hpp"

#include <QList>
#include <QUrl>
#include <QImage>

#include <QCache>
#include <QMutex>
#include <QSet>
#include <QFileInfo>
#include <QFuture>

#include <algorithm>
#include <atomic>

class QString;
class QUrl;
class QImage;
class QDateTime;
class View;

class Node;
class ViewNode;
class LocalNode;

typedef QList<Node*>      NodeList;
typedef QList<ViewNode*>  ViewNodeList;
typedef QList<LocalNode*> LocalNodeList;

class Node {

public:
    enum NodeType {
        ViewTypeNode,
        LocalTypeNode
    } m_Type;

protected:
    enum AddNodePosition {
        RightEnd,
        LeftEnd,
        RightOfPrimary,
        LeftOfPrimary,
        TailOfRightUnreadsOfPrimary,
        HeadOfLeftUnreadsOfPrimary,
    };

    static AddNodePosition m_AddChildViewNodePosition;
    static AddNodePosition m_AddSiblingViewNodePosition;

    View *m_View;

    std::atomic_bool m_Folded;
    QString m_Title;

    Node *m_Parent;
    Node *m_Primary;
    NodeList m_Children;
    quint64 m_Serial;
    static std::atomic<quint64> m_SerialCounter;
    static QRecursiveMutex m_DataMutex;
    static bool m_Booting;
    static QSet<QString> m_AllImageFileName;
    static QSet<QString> m_AllHistoryFileName;

public:
    Node();
    virtual ~Node();

    void Delete(){ delete this;}

    static void SetBooting(bool b);

    static void LoadSettings();
    static void SaveSettings();

    bool IsRead();
    QString ReadableTitle();
    Node *ImageOwner();
    QImage VisibleImage();
    QImage VisibleLargeImage();
    QStringList ChildTitlesLastOpenedFirst(int max);
    QIcon GetIcon();

    virtual bool IsRoot(){ return false;}
    virtual bool IsDirectory(){ return false;}
    virtual bool IsViewNode() const { return false;}
    virtual bool IsDummy()    const { return false;}
    virtual bool HoldsView()  const { return false;}
    virtual bool IsPinned()   const { return false;}
    virtual bool TitleEditable(){ return false;}
    virtual Node *MakeChild() { return nullptr;}
    virtual Node *MakeParent(){ return nullptr;}
    virtual Node *Next()      { return nullptr;}
    virtual Node *Prev()      { return nullptr;}
    virtual ViewNode  *ToViewNode(){ return nullptr;}

    NodeType GetType() const { return m_Type;}
    View *GetView()    const { return m_View;}
    QString GetTitle() const {
        QMutexLocker locker(&m_DataMutex);
        return m_Title;
    }
    quint64 GetSerial() const { return m_Serial;}

    static constexpr quint64 SERIAL_SPAN = quint64(1) << 20;
    static constexpr quint64 SERIAL_CEILING = (quint64(1) << 31) - (quint64(1) << 21);
    static quint64 SerialStart(const QByteArray &kept);
    static quint64 SerialAfter(quint64 start, quint64 next);
    static void SeedSerials(quint64 start);
    static quint64 NextSerial(){ return m_SerialCounter.load();}

    bool GetFolded()   const { return m_Folded;}
    Node *GetParent()  const { return m_Parent;}
    Node *GetPrimary() const { return m_Primary;}
    NodeList GetChildren() const {
        QMutexLocker locker(&m_DataMutex);
        return m_Children;
    }
    NodeList GetSiblings() const {
        static NodeList empty = NodeList();
        if(!m_Parent) return empty;
        return m_Parent->GetChildren();
    }
    NodeList GetAncestors(){
        NodeList list = NodeList();
        Node *nd = this;
        while(nd && !nd->IsRoot()){
            Node *parent = nd->GetParent();
            if(parent) list << parent;
            nd = parent;
        }
        return list;
    }
    NodeList GetDescendants(){
        NodeList list = NodeList();
        foreach(Node *nd, m_Children){
            list << nd->GetDescendants();
        }
        return m_Children + list;
    }
    Node *GetRoot(){
        Node *nd = this;
        while(nd->GetParent() && !nd->IsRoot())
            nd = nd->GetParent();
        return nd;
    }
    bool HasNoChildren() const {
        return m_Children.isEmpty();
    }
    bool HasNoSiblings() const {
        if(!m_Parent) return true;
        return m_Parent->HasNoChildren();
    }
    bool IsParentOf(Node *nd) const {
        return nd ? nd->GetParent() == this : false;
    }
    bool IsPrimaryOf(Node *nd) const {
        return nd ? nd->GetPrimary() == this : false;
    }
    bool IsChildOf(Node *nd) const {
        return nd ? nd->ChildrenContains(const_cast<Node* const>(this)) : false;
    }
    bool IsSiblingOf(Node *nd) const {
        return nd ? nd->SiblingsContains(const_cast<Node* const>(this)) : false;
    }
    bool IsAncestorOf(Node *nd) const {
        return nd ? nd->GetAncestors().contains(const_cast<Node* const>(this)) : false;
    }
    bool IsDescendantOf(Node *nd) const {
        return nd ? const_cast<Node* const>(this)->GetAncestors().contains(nd) : false;
    }
    bool IsPrimaryOfParent() const {
        return IsPrimaryOf(m_Parent);
    }

    void SetView(View *v);
    virtual void SetTitle(const QString &s){
        QMutexLocker locker(&m_DataMutex);
        m_Title = s;
    }

    void SetFolded(bool b)   { m_Folded = b;}
    void SetParent(Node *nd) { m_Parent  = nd;}
    void SetPrimary(Node *nd);
    void ResetPrimaryPath();
    static int PinnedIndex(const NodeList &siblings, int index, bool pinned){
        if(!pinned && index >= siblings.length()) return siblings.length();
        int run = 0;
        while(run < siblings.length() && siblings[run]->IsPinned()) run++;
        return pinned ? qBound(0, index, run) : qBound(run, index, static_cast<int>(siblings.length()));
    }
    static NodeList DropPinned(const NodeList &list){
        NodeList rest;
        foreach(Node *nd, list)
            if(!nd->HoldsPinned()) rest << nd;
        return rest;
    }
    static NodeList SiblingsToClose(const Node *nd, int side){
        const NodeList siblings = nd->GetSiblings();
        const int index = siblings.indexOf(const_cast<Node*>(nd));
        NodeList list;
        for(int i = 0; i < siblings.length(); i++)
            if(side > 0 ? i > index : side < 0 ? i < index : i != index)
                list << siblings[i];
        return DropPinned(list);
    }
    bool HoldsPinned() const {
        if(IsPinned()) return true;
        foreach(Node *child, GetChildren())
            if(child->HoldsPinned()) return true;
        return false;
    }
    void SetChildren(NodeList c){
        QMutexLocker locker(&m_DataMutex);
        std::stable_partition(c.begin(), c.end(), [](Node *nd){ return nd->IsPinned();});
        m_Children = c;
    }
    void ClearChildren(){
        QMutexLocker locker(&m_DataMutex);
        m_Children.clear();
    }
    int ChildrenLength() const {
        return m_Children.length();
    }
    int ChildrenIndexOf(Node *nd) const {
        return m_Children.indexOf(nd);
    }
    bool ChildrenContains(Node *nd) const {
        return m_Children.contains(nd);
    }
    void AppendChild(Node *nd){
        QMutexLocker locker(&m_DataMutex);
        m_Children.insert(PinnedIndex(m_Children, m_Children.length(), nd->IsPinned()), nd);
    }
    void PrependChild(Node *nd){
        QMutexLocker locker(&m_DataMutex);
        m_Children.insert(PinnedIndex(m_Children, 0, nd->IsPinned()), nd);
    }
    void RemoveChild(Node *nd){
        QMutexLocker locker(&m_DataMutex);
        m_Children.removeOne(nd);
    }
    void InsertChild(int i, Node *nd){
        QMutexLocker locker(&m_DataMutex);
        m_Children.insert(PinnedIndex(m_Children, i, nd->IsPinned()), nd);
    }
    void MoveChild(int from, int to){
        QMutexLocker locker(&m_DataMutex);
        Node *nd = m_Children.takeAt(from);
        m_Children.insert(PinnedIndex(m_Children, to, nd->IsPinned()), nd);
    }
    Node *GetChildAt(int i) const {
        return m_Children.at(i);
    }
    Node *GetFirstChild() const {
        if(m_Children.isEmpty()) return nullptr;
        return m_Children.first();
    }
    Node *GetLastChild() const {
        if(m_Children.isEmpty()) return nullptr;
        return m_Children.last();
    }
    Node *TakeFirstChild(){
        QMutexLocker locker(&m_DataMutex);
        if(m_Children.isEmpty()) return nullptr;
        return m_Children.takeFirst();
    }
    Node *TakeLastChild(){
        QMutexLocker locker(&m_DataMutex);
        if(m_Children.isEmpty()) return nullptr;
        return m_Children.takeLast();
    }
    int SiblingsLength() const {
        if(!m_Parent) return 0;
        return m_Parent->ChildrenLength();
    }
    int SiblingsIndexOf(Node *nd) const {
        if(!m_Parent) return 0;
        return m_Parent->ChildrenIndexOf(nd);
    }
    bool SiblingsContains(Node *nd) const {
        if(!m_Parent) return false;
        return m_Parent->ChildrenContains(nd);
    }
    void InsertSibling(int i, Node *nd){
        if(m_Parent) m_Parent->InsertChild(i, nd);
    }
    Node *GetSiblingAt(int i) const {
        if(!m_Parent) return nullptr;
        return m_Parent->GetChildAt(i);
    }
    Node *GetFirstSibling() const {
        if(!m_Parent) return nullptr;
        return m_Parent->GetFirstChild();
    }
    Node *GetLastSibling() const {
        if(!m_Parent) return nullptr;
        return m_Parent->GetLastChild();
    }
    int Index(){
        return SiblingsIndexOf(this);
    }

    virtual QUrl GetUrl()    { return QUrl();}
    virtual QImage GetImage(){ return QImage();}
    virtual QImage GetLargeImage(){ return GetImage();}
    virtual int GetScrollX() { return 0;}
    virtual int GetScrollY() { return 0;}
    virtual float GetZoom()  { return 1.0;}
    virtual QDateTime GetCreateDate(){ return QDateTime();}
    virtual QDateTime GetLastUpdateDate(){ return QDateTime();}
    virtual QDateTime GetLastAccessDate(){ return QDateTime();}

    virtual void SetUrl(const QUrl&){}
    virtual void SetCreateDate(QDateTime){}
    virtual void SetLastUpdateDate(QDateTime){}
    virtual void SetLastAccessDate(QDateTime){}

    virtual void SetLastAccessDateToCurrent(){}
};

class ViewNode : public Node {

private:
    std::atomic_bool m_HoldView;
    std::atomic_bool m_Pinned;

    QUrl m_Url;

    QImage m_Image;
    QString m_ImageFileName;
    std::atomic_bool m_NeedToSaveImage;

    QByteArray m_HistoryData;
    QString m_HistoryFileName;
    std::atomic_bool m_NeedToSaveHistory;

    bool m_OffDisk;
    QFuture<void> m_ImageLoad;

    std::atomic_int m_ScrollX;
    std::atomic_int m_ScrollY;
    std::atomic<float> m_Zoom;
    std::atomic<float> m_MediaTime;

    QDateTime m_CreateDate;
    QDateTime m_LastUpdateDate;
    QDateTime m_LastAccessDate;
    qint64 m_RawDate[3] = {0, 0, 0};
    QTimeZone m_RawDateZone;

    QDateTime ResolvedDate(QDateTime &date, qint64 &raw);

public:
    enum DateField { CreateDate, LastUpdateDate, LastAccessDate };

    ViewNode();
    virtual ~ViewNode() override;

    bool IsRoot() override;
    bool IsDirectory() override;
    bool IsViewNode() const override;
    bool HoldsView() const override;
    bool IsPinned() const override;
    bool TitleEditable() override;

    void SetHoldView(bool b);
    void SetPinned(bool b);

    ViewNode *MakeChild(int);
    ViewNode *MakeChild() override;
    ViewNode *MakeParent() override;
    ViewNode *MakeSibling();
    int SiblingInsertIndex() const;
    ViewNode *NewDir();
    ViewNode *Next() override;
    ViewNode *Prev() override;
    ViewNode *ToViewNode() override { return this;}
    ViewNode *Clone(ViewNode *parent = nullptr, bool offDisk = false);
    ViewNode *New();

    QUrl GetUrl() override;
    QImage GetImage() override;
    QImage GetLargeImage() override;
    int GetScrollX() override;
    int GetScrollY() override;
    float GetZoom() override;
    float GetMediaTime();
    QDateTime GetCreateDate() override;
    QDateTime GetLastUpdateDate() override;
    QDateTime GetLastAccessDate() override;

    void SetTitle(const QString &title) override;
    void SetUrl(const QUrl &u) override;
    void SetCreateDate(QDateTime) override;
    void SetLastUpdateDate(QDateTime) override;
    void SetLastAccessDate(QDateTime) override;
    void SetRawDate(DateField field, qint64 raw, const QTimeZone &zone);
    void DateStamps(QString &create, QString &lastUpdate, QString &lastAccess);
    bool IsDateUnresolved(DateField field);

    void SetLastAccessDateToCurrent() override;

    void SetImage(const QImage &i, bool offTheRecord);
    void SetScrollX(int x);
    void SetScrollY(int y);
    void SetZoom(float z);
    void SetMediaTime(float t);

    QString GetImageFileName();
    void SetImageFileName(const QString &path);

    void SaveImageIfNeed();

    QByteArray GetHistoryData();
    void SetHistoryData(const QByteArray &data, bool offTheRecord);

    QString GetHistoryFileName();
    void SetHistoryFileName(const QString &path);

    void SaveHistoryIfNeed();

    void SetOffDisk(bool off);
    bool IsOffDisk();
};

class LocalNode : public Node {

public:

    QUrl m_Url;
    bool m_Checked;
    bool m_DirFlag;
    static QMutex m_DiskAccessMutex;

    struct FileImage {
        QImage image;
        int iconSide = 0;
    };
    static FileImage GetFileImage(const QString &path);
    static void SetFileImage(const QString &path, const FileImage &image);
    static void RemoveFileImage(const QString &path);
    static void ClearFileImages();
    static void RaiseFileImageLimit(int count);

    QDateTime m_CreateDate;
    QDateTime m_LastUpdateDate;
    QDateTime m_LastAccessDate;

    LocalNode();
    virtual ~LocalNode() override;

    bool IsRoot() override;
    bool IsDirectory() override;
    bool IsViewNode() const override;
    bool TitleEditable() override;
    void SetTitle(const QString&) override;

    QUrl GetUrl() override;
    void SetUrl(const QUrl&) override;

    QImage GetImage() override;

    QDateTime GetCreateDate() override;
    QDateTime GetLastUpdateDate() override;
    QDateTime GetLastAccessDate() override;
};

#endif
