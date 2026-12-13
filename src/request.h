#ifndef REQUEST_H
#define REQUEST_H

#include "transaction.h"

int handle_request(Transaction *t);
int forward_request(Transaction *t);

#endif // !REQUEST_H
