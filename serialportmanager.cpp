#include "serialportmanager.h"
#include <QDebug>

/**
 * @brief Constructor for SerialPortManager.
 * 
 * Initializes the QSerialPort member.
 * @param parent The parent QObject.
 */
SerialPortManager::SerialPortManager(QObject *parent) : QObject(parent)
{
    // Initialize the serial port object.
    m_serialPort = new QSerialPort(this);
    // Connect the readyRead signal to handle incoming data.
    connect(m_serialPort, &QSerialPort::readyRead, this, &SerialPortManager::handleReadyRead);
    // Connect the errorOccurred signal to handle port errors.
    connect(m_serialPort, &QSerialPort::errorOccurred, this, &SerialPortManager::handleError);
}

/**
 * @brief Destructor for SerialPortManager.
 * 
 * Closes the serial port if it is open. The QSerialPort object is managed by Qt's parent-child system.
 */
SerialPortManager::~SerialPortManager()
{
    // Disconnect the port if it's open.
    disconnectPort();
    // m_serialPort will be deleted by QObject parent-child mechanism.
}

/**
 * @brief Gets a list of available serial ports on the system.
 * @return A QList of QSerialPortInfo objects, each representing an available port.
 */
QList<QSerialPortInfo> SerialPortManager::availablePorts() const
{
    // Return the list of available serial ports.
    return QSerialPortInfo::availablePorts();
}

/**
 * @brief Connects to the specified serial port with the given parameters.
 * @param portName The name of the serial port (e.g., "COM3" on Windows, "/dev/ttyUSB0" on Linux).
 * @param baudRate The baud rate for the communication (e.g., 9600, 115200).
 * @return True if the connection attempt is initiated successfully, false if parameters are invalid or port is already open.
 */
bool SerialPortManager::connectPort(const QString &portName, qint32 baudRate)
{
    // If already connected, disconnect first.
    if (m_serialPort->isOpen()) {
        qDebug() << "Serial port already open. Disconnecting first.";
        disconnectPort();
    }
    
    // Set the port name.
    m_serialPort->setPortName(portName);
    // Set the baud rate.
    m_serialPort->setBaudRate(baudRate);
    // Set data bits (usually 8).
    m_serialPort->setDataBits(QSerialPort::Data8);
    // Set parity (usually None).
    m_serialPort->setParity(QSerialPort::NoParity);
    // Set stop bits (usually 1).
    m_serialPort->setStopBits(QSerialPort::OneStop);
    // Set flow control (usually None).
    m_serialPort->setFlowControl(QSerialPort::NoFlowControl);

    // Attempt to open the port in ReadWrite mode.
    if (m_serialPort->open(QIODevice::ReadWrite)) {
        // Log success and emit connected signal.
        qDebug() << "Serial port" << portName << "connected successfully.";
        emit portConnected();
        return true;
    } else {
        // Log failure and emit error signal.
        qDebug() << "Failed to connect to serial port" << portName << ":" << m_serialPort->errorString();
        emit portError(m_serialPort->errorString());
        return false;
    }
}

/**
 * @brief Disconnects from the currently connected serial port.
 */
void SerialPortManager::disconnectPort()
{
    // Check if the port is open.
    if (m_serialPort->isOpen()) {
        // Close the port.
        m_serialPort->close();
        // Log disconnection and emit disconnected signal.
        qDebug() << "Serial port disconnected.";
        emit portDisconnected();
    }
}

/**
 * @brief Writes data to the open serial port.
 * @param data The QByteArray containing the data to be sent.
 * @return True if data was written successfully, false if the port is not open or an error occurred.
 */
bool SerialPortManager::writeData(const QByteArray &data)
{
    // Check if the port is open.
    if (m_serialPort->isOpen()) {
        // Write data and check for errors.
        if (m_serialPort->write(data) == -1) {
            qDebug() << "Failed to write data to serial port:" << m_serialPort->errorString();
            return false;
        }
        return true;
    }
    // Log if port is not open.
    qDebug() << "Cannot write data, serial port is not open.";
    return false;
}

/**
 * @brief Checks if the serial port is currently connected (open).
 * @return True if the port is open, false otherwise.
 */
bool SerialPortManager::isConnected() const
{
    // Return the open status of the serial port.
    return m_serialPort->isOpen();
}

/**
 * @brief Slot called when data is available to be read from the serial port.
 * 
 * Reads all available data and emits the dataReceived signal.
 */
void SerialPortManager::handleReadyRead()
{
    // Read all available data from the port.
    QByteArray data = m_serialPort->readAll();
    // Log received data (optional, can be verbose).
    // qDebug() << "Serial data received:" << data.toHex();
    // Emit the dataReceived signal.
    emit dataReceived(data);
}

/**
 * @brief Slot called when a serial port error occurs.
 * @param error The QSerialPort::SerialPortError enum value indicating the type of error.
 */
void SerialPortManager::handleError(QSerialPort::SerialPortError error)
{
    // Ignore NoError.
    if (error == QSerialPort::NoError) {
        return;
    }
    // Get the error string.
    QString errorString = m_serialPort->errorString();
    // Log the error.
    qDebug() << "Serial port error:" << errorString << "(Code:" << error << ")";
    // Emit the portError signal.
    emit portError(errorString);
    // Optionally, disconnect or attempt to recover based on the error type.
    // For example, if it's a resource error, the port might have been unplugged.
    if (error == QSerialPort::ResourceError) {
        disconnectPort(); // Disconnect if a resource error occurs
    }
}
