// QFileSystemWatcher for Qt on the Switch, which is built without it
// (FEATURE_filesystemwatcher=OFF): it remembers its paths and never
// signals. The app watches theme files and Flatpak updates with it.
#pragma once

#include <QtCore/QObject>
#include <QtCore/QStringList>

class QFileSystemWatcher : public QObject {
	Q_OBJECT

public:
	explicit QFileSystemWatcher(QObject *parent = nullptr) : QObject(parent) {
	}
	explicit QFileSystemWatcher(
		const QStringList &paths,
		QObject *parent = nullptr)
	: QObject(parent) {
		addPaths(paths);
	}

	bool addPath(const QString &path) {
		if (path.isEmpty() || _files.contains(path)) {
			return false;
		}
		_files.push_back(path);
		return true;
	}
	QStringList addPaths(const QStringList &paths) {
		for (const auto &path : paths) {
			addPath(path);
		}
		return QStringList();
	}
	bool removePath(const QString &path) {
		return _files.removeAll(path) > 0;
	}
	QStringList removePaths(const QStringList &paths) {
		for (const auto &path : paths) {
			removePath(path);
		}
		return QStringList();
	}
	[[nodiscard]] QStringList files() const {
		return _files;
	}
	[[nodiscard]] QStringList directories() const {
		return QStringList();
	}

Q_SIGNALS:
	void fileChanged(const QString &path);
	void directoryChanged(const QString &path);

private:
	QStringList _files;

};
