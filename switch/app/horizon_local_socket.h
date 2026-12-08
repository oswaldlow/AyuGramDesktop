// QLocalServer / QLocalSocket for the Nintendo Switch.
//
// Qt for the Switch is built without local sockets: one app runs at a time,
// so there is never a running instance to talk to. Core::Sandbox uses them
// to find out whether it is the first instance; these stand-ins answer "no
// server found" at once, so it always starts as the only instance.
#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QObject>
#include <QtCore/QString>

class QLocalSocket : public QObject {
	Q_OBJECT

public:
	enum LocalSocketError {
		ConnectionRefusedError,
		PeerClosedError,
		ServerNotFoundError,
		SocketAccessError,
		SocketResourceError,
		SocketTimeoutError,
		DatagramTooLargeError,
		ConnectionError,
		UnsupportedSocketOperationError,
		UnknownSocketError,
		OperationError,
	};
	enum LocalSocketState {
		UnconnectedState,
		ConnectingState,
		ConnectedState,
		ClosingState,
	};
	enum SocketOption {
		NoOptions = 0x00,
		AbstractNamespaceOption = 0x01,
	};

	explicit QLocalSocket(QObject *parent = nullptr);

	void setSocketOptions(SocketOption options) {
	}
	void connectToServer(const QString &name);
	[[nodiscard]] bool waitForConnected(int msecs = 30000) {
		return false;
	}
	[[nodiscard]] bool waitForBytesWritten(int msecs = 30000) {
		return false;
	}
	[[nodiscard]] bool waitForReadyRead(int msecs = 30000) {
		return false;
	}
	[[nodiscard]] LocalSocketError error() const {
		return ServerNotFoundError;
	}
	[[nodiscard]] LocalSocketState state() const {
		return UnconnectedState;
	}
	qint64 write(const char *data, qint64 size) {
		return -1;
	}
	qint64 write(const QByteArray &data) {
		return -1;
	}
	[[nodiscard]] qint64 bytesToWrite() const {
		return 0;
	}
	[[nodiscard]] QByteArray readAll() {
		return QByteArray();
	}
	void close() {
	}

Q_SIGNALS:
	void connected();
	void disconnected();
	void errorOccurred(QLocalSocket::LocalSocketError socketError);
	void bytesWritten(qint64 bytes);
	void readyRead();

};

class QLocalServer : public QObject {
	Q_OBJECT

public:
	enum SocketOption {
		NoOptions = 0x00,
		AbstractNamespaceOption = 0x01,
	};

	explicit QLocalServer(QObject *parent = nullptr);

	void setSocketOptions(SocketOption options) {
	}
	bool listen(const QString &name) {
		return true;
	}
	[[nodiscard]] QLocalSocket *nextPendingConnection() {
		return nullptr;
	}
	[[nodiscard]] QString errorString() const {
		return QString();
	}
	void close() {
	}

Q_SIGNALS:
	void newConnection();

};
