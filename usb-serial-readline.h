/*
 * usb-serial-readline.h - Library for buffered serial line reading from USB Host
*/

#ifndef USB_SERIAL_READLINE_H
#define USB_SERIAL_READLINE_H

#include <Arduino.h>
#include <string.h>
#include <USBH/Users/shuhad/Downloads/BleuIOTeensy/BleuIOTeensy.inoost_t36.h>

class UsbLineQueue
{
private:
    typedef struct
    {
        char *line;
        void *next;
    } Line;

    Line *first = NULL, *last = NULL;
    int _size = 0;

public:
    void add(char *line)
    {
        Line *l = new Line;

        l->line = line;
        l->next = NULL;

        if (last != NULL)
            last->next = l;
        last = l;

        if (first == NULL)
            first = last;

        _size++;
    }

    char *get()
    {
        Line *l = first;

        first = (Line *)l->next;
        
        if (first == NULL)
            last = NULL;
        
        char *line = l->line;
        
        delete l;
        _size--;
        
        return line;
    }

    boolean isEmpty()
    {
        return first == NULL;
    }

    int size()
    {
        return _size;
    }

    int firstLineLength()
    {
        return strlen(first->line);
    }
};

class UsbSerialLineReader
{
private:
    UsbLineQueue queue;
    USBSerial_BigBuffer *hs;

    int buffer_len = 0;
    int buffer_limit;
    char *buffer;

public:
    UsbSerialLineReader(USBSerial_BigBuffer &hs)
    {
        initialize(hs, 1024);
    }

    ~UsbSerialLineReader()
    {
        delete buffer;
    }

    int available()
    {
        return queue.size();
    }

    int len()
    {
        return queue.firstLineLength();
    }

    void poll();
    void read(char *);

private:
    void initialize(USBSerial_BigBuffer &hs, int bufsize)
    {
        this->hs = &hs;
        buffer = new char[bufsize];
        buffer_limit = bufsize;
    }
};

#endif
