// See horizon_local_socket.h.
#include "horizon_local_socket.h"

#include <QtCore/QMetaObject>

QLocalSocket::QLocalSocket(QObject *parent) : QObject(parent) {
}

void QLocalSocket::connectToServer(const QString &name) {
	// Like the real one: the error comes later, from the event loop.
	QMetaObject::invokeMethod(this, [=] {
		Q_EMIT errorOccurred(ServerNotFoundError);
	}, Qt::QueuedConnection);
}

QLocalServer::QLocalServer(QObject *parent) : QObject(parent) {
}
