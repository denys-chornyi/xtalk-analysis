//
//  ONoC-Other.hpp
//  psion-sa
//
//  Created by Alexandre on 30/01/2020.
//  Copyright © 2020 Alexandre Truppel. All rights reserved.
//

#ifndef ONoC_Other_hpp
#define ONoC_Other_hpp

#define FATAL(error) \
do {\
std::cout << "Fatal error on " << __FILE__ << ":" << __LINE__ << " (" << __func__ << ") -> " << error << std::endl; \
exit(-1); \
} while(0);

#endif /* ONoC_Other_hpp */
