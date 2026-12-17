#pragma once


#include <array>
#include <cstddef>
#include <pico/platform/common.h>
#include <tuple>
#include "embedded_hal/traits.hpp"
#include "drivers/gpio.hpp"
#include "types.hpp"
 

using RotationMatrixOffset = std::array< std::tuple<u32,u32>, 4>;

namespace st7789
{
    constexpr size_t CHUNK_SIZE = 4096;


}


enum class Rotation : u8
{
    Portrait = 0,
    Landscape   = 0x60,
    InvertedPortrait = 0xC0,
    InvertedLandscape = 0xA0,
};

size_t rotation_to_index(Rotation r)
{
    switch (r)
    {
        case Rotation::Portrait:
            return 0;
        case Rotation::Landscape:
            return 1;
        case Rotation::InvertedPortrait:
            return 2;
        case Rotation::InvertedLandscape:
            return 3;
    }
}


enum class ColorMode : u8 
{
    ColorMode65k = 0x50,
    ColorMode262k = 0x60,
    ColorMode12bit = 0x03,
    ColorMode16bit = 0x05,
    ColorMode18bit = 0x06,
    ColorMode16m = 0x07,
};




enum class DisplayFormat : u8 
{
    Display_240_240,
    Display_240_320,
    Display_170_320,
    Display_135_240,
    Display_128_160,
    Display_80_160,
    Display_128_128,
};


constexpr RotationMatrixOffset PIXEL_OFFSET_240X240 = 
{
    /*Portrait:*/          std::tuple{0,   0},
    /*Landscape:*/         std::tuple{0,   0},
    /*InvertedPortrait:*/  std::tuple{0,  80},
    /*InvertedLandscape:*/ std::tuple{80,  0},    
};

constexpr RotationMatrixOffset PIXEL_OFFSET_240X320 = 
{
    /*Portrait:*/          std::tuple{0,  0},
    /*Landscape:*/         std::tuple{0,  0},
    /*InvertedPortrait:*/  std::tuple{0,  0},
    /*InvertedLandscape:*/ std::tuple{0,  0},    
};

constexpr RotationMatrixOffset PIXEL_OFFSET_170X320 = 
{
    /*Portrait:*/          std::tuple{35,  0},
    /*Landscape:*/         std::tuple{0,  35},
    /*InvertedPortrait:*/  std::tuple{35,  0},
    /*InvertedLandscape:*/ std::tuple{0,  35},    
};

constexpr RotationMatrixOffset PIXEL_OFFSET_135X240 = 
{
    /*Portrait:*/          std::tuple{52, 40},
    /*Landscape:*/         std::tuple{40, 53},
    /*InvertedPortrait:*/  std::tuple{53, 40},
    /*InvertedLandscape:*/ std::tuple{40, 52},    
};


constexpr RotationMatrixOffset PIXEL_OFFSET_128X160 = 
{
    /*Portrait:*/          std::tuple{0,  0},
    /*Landscape:*/         std::tuple{0,  0},
    /*InvertedPortrait:*/  std::tuple{0,  0},
    /*InvertedLandscape:*/ std::tuple{0,  0},      
};

constexpr RotationMatrixOffset PIXEL_OFFSET_80X160 = 
{
    /*Portrait:*/          std::tuple{26, 1},
    /*Landscape:*/         std::tuple{1, 26},
    /*InvertedPortrait:*/  std::tuple{26, 1},
    /*InvertedLandscape:*/ std::tuple{1, 26},      
};

constexpr RotationMatrixOffset PIXEL_OFFSET_128X128 = 
{
    /*Portrait:*/          std::tuple{2, 1},
    /*Landscape:*/         std::tuple{1, 2},
    /*InvertedPortrait:*/  std::tuple{2, 3},
    /*InvertedLandscape:*/ std::tuple{3, 2},      
};
 


enum class Commands : u8
{
    Nop = 0x00,
    Swreset = 0x01,
    Rddid = 0x04,
    Rddst = 0x09,
    Slpin = 0x10,
    Slpout = 0x11,
    Ptlon = 0x12,
    Noron = 0x13,
    Invoff = 0x20,
    Invon = 0x21,
    Dispoff = 0x28,
    Dispon = 0x29,
    Caset = 0x2A,
    Raset = 0x2B,
    Ramwr = 0x2C,
    Ramrd = 0x2E,
    Ptlar = 0x30,
    Vscrdef = 0x33,
    Colmod = 0x3A,
    Madctl = 0x36,
    Vscsad = 0x37,
};





template<
    embedded_hal::output::IsOutput Output,
    embedded_hal::blocking::IsBlockingWrite Spi,
    embedded_hal::delay::IsDelay Timer
>
class St7789
{
    Spi& m_spi{};   // spi instance
    Output& m_dc{}; // data command pin
    Output& m_cs{}; // chip select pin
    Output& m_bl{}; // black light select pin

    Timer& m_timer{};
    
    Rotation m_rotation{};

    // height & width used internally in the lcd. They can be interverted when rotations are used
    u16 m_height{}; 
    u16 m_width{};

    // physical height & width used internally in the device
    u16 m_display_height{}; 
    u16 m_display_width{}; 


    u16 m_x_offset{};
    u16 m_y_offset{};

    
    inline void send_command(Commands cmd)
    {
        m_cs.set_low();     
        
        m_dc.set_low()(); // command
        m_spi.write_blocking( {(u8)cmd} );

        m_cs.set_high();
    }
    inline void send_data(std::span<u8> data)
    {

        m_cs.set_low();     

        m_dc.set_high(); // data 
        m_spi.write_blocking(data);

        m_cs.set_high();
    }
    inline void send_command_data(Commands cmd, std::span<u8> data)
    {
        m_cs.set_low();     
        m_dc.set_low()(); // command
        m_spi.write_blocking( {(u8)cmd} );
        m_dc.set_high(); // data 
        m_spi.write_blocking(data);
        m_cs.set_high();
    }

    void soft_reset()
    {
        send_command(Commands::Swreset);
        m_timer.delay_ms(150);
    }
public:
    explicit St7789(Spi& spi, Timer& timer, Output& dc, Output& cs, Output& bl, u16 height, u16 width, Rotation r)
        : m_spi{spi}, 
        m_timer{timer},
        m_dc{dc},
        m_cs{cs}, 
        m_bl{bl}, 
        m_height{height}, 
        m_width{width}
    {
        soft_reset();
        set_sleep_mode(false);
        // i.set_color_mode(ColorMode::ColorMode65k | ColorMode::ColorMode16bit).await?;
        m_timer.delay_ms(50);
        set_rotation(r);
        set_inversion_mode(true);          
        m_timer.delay_ms(10);
        send_command(Commands::Noron);
        m_timer.delay_ms(10);          
        // i.fill(0).await?;
        send_command(Commands::Dispon);
        set_blacklight(true);
        m_timer.delay_ms(500);          
    }
    void set_rotation(Rotation new_rotation)
    {
        const RotationMatrixOffset* matrix = &PIXEL_OFFSET_240X240;

        if(m_display_width == 240)
        {
            if(m_display_height == 240)
            {
                matrix = &PIXEL_OFFSET_240X240;
            }
            else if(m_display_height == 320)
            {
                matrix = &PIXEL_OFFSET_240X320;
            }
        }
        else if(m_display_width == 128)
        {
            if(m_display_height == 128)
            {
                matrix = &PIXEL_OFFSET_128X128;
            }
            else if(m_display_height == 160)
            {
                matrix = &PIXEL_OFFSET_128X160;
            }
        }
        else if (m_display_width == 170 && m_display_height == 320)
        {
            matrix = &PIXEL_OFFSET_170X320;
        }
        else if (m_display_width == 135 && m_display_height == 240)
        {
            matrix = &PIXEL_OFFSET_135X240;
        }
        else if (m_display_width == 80 && m_display_height == 160)
        {
            matrix = &PIXEL_OFFSET_80X160;
        }


        auto[x_offset, y_offset] = (*matrix)[rotation_to_index(new_rotation)];

        m_x_offset = x_offset;
        m_y_offset = y_offset;
     
        switch (new_rotation)
        {
            case Rotation::Portrait:
            case Rotation::InvertedPortrait:
                m_width  = m_display_width;
                m_height = m_display_height;
                break;
            case Rotation::Landscape:
            case Rotation::InvertedLandscape:
                m_width  = m_display_height;
                m_height = m_display_width;
                break;
        }

        m_rotation = new_rotation;

        this->send_command_data(Commands::Madctl, {(u8)new_rotation});

    }

    void set_offset(u16 x, u16 y)
    {
        m_x_offset = x;
        m_y_offset = y;
    }
    void set_sleep_mode(bool v) const 
    {
        v? send_command(Commands::Slpin) : send_command(Commands::Slpout); 
    }
    void set_inversion_mode(bool v) const 
    {
        v? send_command(Commands::Invon) : send_command(Commands::Invoff); 
    }
    void set_blacklight(bool v) const 
    {
        m_bl.set_level(static_cast<embedded_hal::gpio::Level>(v));
    } 
    auto get_display_size() -> std::tuple<u32, u32> 
    {
        return {m_width, m_height};
    }

    void set_rows(u16 start, u16  end)
    {
        assert(start <= end && end <= m_height);
        send_command_data(Commands::Raset,
            {(u8)((start + m_y_offset) >> 8), (u8)((start + m_y_offset) & 0xff), (u8)((end+m_y_offset) >> 8), (u8)((end+m_y_offset) & 0xff)});
    }
    void set_columns(u16 start, u16 end) 
    {
        assert(start <= end && end <= m_width);
        this->send_command_data(Commands::Caset,
            {(u8)((start + m_x_offset) >> 8), (u8)((start + m_x_offset) & 0xff), (u8)((end + m_x_offset) >> 8), (u8)((end + m_x_offset) & 0xff)}
        );
    }

    void set_window(u16 start_x, u16 start_y, u16 end_x, u16 end_y)
    {
        set_columns(start_x, end_x);
        set_rows(start_y, end_y);
        send_command(Commands::Ramwr);
    }


    void draw_solid_rect(u16 x, u16 y, u16 width, u16 height, u16 color) 
    {
        set_window(x, y, x + width - 1, y + height - 1);

        u8 pixel[] = {(u8)(color >> 8), (u8)(color & 0xff)};


        // We write "chunks" amount of "chunk_size" pixels into the buffer
        // there are a total of (width x height) = chunks * CHUNK_SIZE + REST pixels
        auto chunks = (width * height) / st7789::CHUNK_SIZE; 
        auto rest   = (width * height) % st7789::CHUNK_SIZE;


        u8 buf[2*st7789::CHUNK_SIZE] = {0};


        // We write our pixel color into the buffer
        for(size_t i = 0; i < st7789::CHUNK_SIZE; i += 2)
        {
            buf[i]     = pixel[0];
            buf[i + 1] = pixel[1];
        }

        // send our chunk-sized buffer "chunks" time to the lcd screen
        for(size_t n = 0; n < chunks; n++)
        {
            send_data(buf);
        }

        // send the rest
        if(rest > 0) 
        {
            send_data(std::span(buf).subspan(0, 2*rest));
        }
    }

};



// static_assert(embedded_hal::input::IsInput<Input>, "Input must implement Input traits");
 
