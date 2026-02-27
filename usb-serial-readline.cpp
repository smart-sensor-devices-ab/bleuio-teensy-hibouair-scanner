#include "usb-serial-readline.h"

void UsbSerialLineReader::poll()
{
    while (hs->available()) {
        char c = hs->read();

        if (buffer_len >= buffer_limit)
            return;

        buffer[buffer_len++] = c;

        if (c == '\n') {
            buffer[buffer_len - 1] = 0;
            char *line = new char[buffer_len];
            strcpy(line, buffer);
            queue.add(line);
            buffer_len = 0;
        }
    }
}

void UsbSerialLineReader::read(char *line)
{
    char *l = queue.get();
    strcpy(line, l);
    delete l;
}
