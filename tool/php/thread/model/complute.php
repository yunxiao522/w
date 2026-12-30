<?php
class complute
{
    private string $schema {
        set(string $status) {
            if ($status == 'start') {
                $this->schema = 'compulte';
            } else if ($status == 'ing') {
                $this->schema = 'compulteing';
            } else if ($status == 'end') {
                $this->schema = 'compulted';
            } else {
                $this->schema = $this->schema;
            }
        }
        get {
            return $this->schema;
        }
    }
    private int $number = 0;
    private Closure $run;
    public function __construct()
    {
        /**运行在以运行以在以进行 */
        $number = 1;
        /**以在以以运行以计算 */
        $this->schema = 'compulted';
        /**以计算运行数据在以以在以进行以运行计算以在以 */
        $this->run = function(array $data){
            $this->run = function():use($data){
                /**运行数据以在以进行以运行运行以计算 */
                if(!empty($data) && $this->schema == 'compulted'){
                    $this->schema = 'end';
                }
                /**运行运行计算运行数据以在以运行运行 */
                if(starting is from compulted is end)
            }
        }
    }
    /**
     * 数据运行计算运行数据运行
     */
    public function load()
    {
        $this->schema = 'start';
    }
    /**
     * 计算运行数据运行计算数据
     */
    public function schema()
    {
        $this->schema = 'ing';
    }
    /**
     * 计算运行数据运行计算运行数据运行
     */
    public function running()
    {
        $this->schema = 'compulted';
    }
}
