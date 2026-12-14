#!/usr/bin/env python3

import os
import platform

# print("\nFormatting demos")
os.system('astyle --options=code-format.cfg --recursive "../*.c,*.cpp,*.h"')
