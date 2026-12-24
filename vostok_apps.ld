SECTIONS
{
    .vostok_apps :
    {
        PROVIDE(__start_apps = .);
        KEEP(*(.vostok_apps))
        PROVIDE(__stop_apps = .);
    }
}
INSERT AFTER .text;
