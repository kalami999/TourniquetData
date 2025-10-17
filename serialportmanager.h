#ifndef SERIALPORTMANAGER_H
#define SERIALPORTMANAGER_H

#include <QObject>
#include <QSerialPort>
#include <QSerialPortInfo>

/**
 * @brief Manages serial port communication.
 * 
 * This class handles discovering available serial ports, connecting to a port,
 * disconnecting, and sending/receiving data.
 */
class SerialPortManager : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief Constructor for SerialPortManager.
     * @param parent The parent QObject, defaults to nullptr.
     */
    explicit SerialPortManager(QObject *parent = nullptr);
    
    /**
     * @brief Destructor for SerialPortManager.
     */
    ~SerialPortManager();

    /**
     * @brief Gets a list of available serial ports.
     * @return A QList of QSerialPortInfo objects.
     */
    QList<QSerialPortInfo> availablePorts() const;
    
    /**
     * @brief Connects to the specified serial port.
     * @param portName The name of the port to connect to (e.g., "COM3").
     * @param baudRate The baud rate for the connection.
     * @return True if the connection attempt is initiated, false otherwise.
     */
    bool connectPort(const QString &portName, qint32 baudRate = QSerialPort::Baud9600);
    
    /**
     * @brief Disconnects from the currently connected serial port.
     */
    void disconnectPort();
    
    /**
     * @brief Writes data to the serial port.
     * @param data The QByteArray containing the data to send.
     * @return True if data was written successfully, false otherwise.
     */
    bool writeData(const QByteArray &data);
    
    /**
     * @brief Checks if the serial port is currently connected.
     * @return True if connected, false otherwise.
     */
    bool isConnected() const;

signals:
    /**
     * @brief Signal emitted when data is received from the serial port.
     * @param data The received QByteArray.
     */
    void dataReceived(const QByteArray &data);
    
    /**
     * @brief Signal emitted when the serial port is successfully connected.
     */
    void portConnected();
    
    /**
     * @brief Signal emitted when the serial port is disconnected.
     */
    void portDisconnected();
    
    /**
     * @brief Signal emitted when a serial port error occurs.
     * @param errorString A string describing the error.
     */
    void portError(const QString &errorString);

private slots:
    /**
     * @brief Slot to handle incoming data from the serial port.
     */
    void handleReadyRead();
    
    /**
     * @brief Slot to handle serial port errors.
     * @param error The type of error that occurred.
     */
    void handleError(QSerialPort::SerialPortError error);

private:
    QSerialPort *m_serialPort; ///< Pointer to the QSerialPort object.
};

#endif // SERIALPORTMANAGER_H
