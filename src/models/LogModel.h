#ifndef LOGMODEL_H
#define LOGMODEL_H

#include "LogTableModel.h"

/**
 * @brief Compatibility alias for LogTableModel
 *
 * @details This is kept for backward compatibility with existing code.
 * LogModel is now an adapter that internally uses LogModelCore
 * and implements QAbstractTableModel interface.
 *
 * @deprecated Use LogTableModel directly for new code
 * @author SimpleLogView Team
 * @date 2026-01-23
 */
class LogModel : public LogTableModel {
public:
    explicit LogModel(QObject* parent = nullptr)
        : LogTableModel(parent)
    {
        // Create and set core model
        auto core = new LogModelCore(this);
        setCoreModel(core);
    }

    ~LogModel() override = default;
};

#endif // LOGMODEL_H
