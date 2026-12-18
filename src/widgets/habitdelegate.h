#ifndef HABITDELEGATE_H
#define HABITDELEGATE_H

#include <QStyledItemDelegate>

// Рисует карточку привычки и управляет редактором её названия.
class HabitDelegate : public QStyledItemDelegate
{
public:
    explicit HabitDelegate(QObject *parent = nullptr);
    // Создаёт редактор названия привычки при редактировании строки.
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    // Переносит название из модели в виджет редактора.
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    // Проверяет и сохраняет введённое название в модели.
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    // Размещает редактор в границах выбранной карточки.
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;
    // Рисует карточку привычки, состояние и дополнительные сведения.
    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
};

#endif // HABITDELEGATE_H
