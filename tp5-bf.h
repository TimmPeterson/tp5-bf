/* PROJECT     : tp5-bf 
 * FILE NAME   : tp5-bf.h
 * PROGRAMMER  : Tim Peterson
 * LAST UPDATE : 26.12.2025
 * PURPOSE     : Compile-time interpreter for Brainfuck using variadic templates.
 * LICENSE     : MIT License
 * NOTE        : Use compiler/IDE with C++23 support. 
 */

#include <utility>
#include <type_traits>


/* Main project namespace */
namespace tp5::bf
{
  using byte = char;

#pragma region type switch

  // Single case representation type
  // <condition,result>
  template <bool Cond, typename T>
  struct Case {
      static constexpr bool value = Cond;
      using type = T;
  };
  
  // Switch semantics for types and templates
  template <typename...>
  struct TypeSwitch;
  
  // End of chain
  template <typename Default>
  struct TypeSwitch<Default> {
      using type = Default;
  };
  
  // Common case
  template <typename Head, typename... Tail>
  struct TypeSwitch<Head, Tail...> {
      using type = std::conditional_t<
          Head::value,
          typename Head::type,
          typename TypeSwitch<Tail...>::type
      >;
  };

#pragma endregion type switch

#pragma region commands

  struct command {};
  struct r     : command {}; // Move right  
  struct l     : command {}; // Move left 
  struct incr  : command {}; // Increment
  struct decr  : command {}; // Decrement
  struct start : command {}; // Start of a cycle
  struct end   : command {}; // End   of a cycle
 
  // Concept that checks if a certain type is abstraction for command
  template<typename T>
    concept derived_from_command = std::is_base_of_v<command, T>;

  // Array of commands
  template<derived_from_command... Cmds>
    struct commands {};

  // Utility method that pusher new command into a list of commands 
  template<derived_from_command New, typename C>
    struct insert {};

  template<derived_from_command New, derived_from_command... Cmds>
    struct insert<New, commands<Cmds...>> 
    {
      using result = commands<New, Cmds...>;
    };

  // Translate sequence of char commands to a sequence of abstract tokens.
  template<char... Cmds>
    struct char_commands 
    {
    };

  template<char Head, char... Rest>
    struct char_commands<Head, Rest...> 
    {
      using result = 
        insert<
          typename TypeSwitch<
            Case<Head == '>', r    >,
            Case<Head == '<', l    >,
            Case<Head == '+', incr >,
            Case<Head == '-', decr >,
            Case<Head == '[', start>,
            Case<Head == ']', end  >,
            Case<true, incr>
          >::type, 
          typename char_commands<Rest...>::result
        >::result; 
    };

  template<>
    struct char_commands<> 
    { 
      using result = commands<>; 
    };

#pragma endregion commands

  // Array of numbers representation type
  template<byte... Nums>
    struct stack {};

#pragma region get

  // Get an N-th element of a stack method
  template<typename S, int N>
    struct get {};
  
  template<byte First, byte... Nums, int N>
    struct get<stack<First, Nums...>, N> : public get<stack<Nums...>, N - 1>
    {
    };

  template<byte First, byte... Nums>
    struct get<stack<First, Nums...>, 0>
    {
      static constexpr byte value = First;
    };

#pragma endregion get

#pragma region add

  // Add a certain element to a stack on a certain position method
  template<typename S, int N, byte V, byte... Rest>
    struct add {};

  template<byte First, byte... Nums, int N, byte V, byte... Rest>
    struct add<stack<First, Nums...>, N, V, Rest...> : 
      add<stack<Nums...>, N - 1, V, Rest..., First> 
    {
    };
   
  template<byte First, byte... Nums, byte V, byte... Rest>
    struct add<stack<First, Nums...>, 0, V, Rest...>
    {
      using result = stack<Rest..., (const byte)(First + V), Nums...>;
    };

#pragma endregion add


  template<typename S, int Cur, typename C, int Depth = 0, typename PrevC = commands<r, l>, int DepthBack = 0>
    struct Execute {};

  template<
    typename    S,            // Stack                    
    int         Cur,          // Pointer        
    typename... RestCommands, // Further commands to execute                   
    int         Depth,        // Depth of 'start's tokens (going forward)          
    typename    FirstPrevCmd, // Head of list of previous commands                  
    typename... PrevCommands, // Rest previous commands                  
    int         DepthBack     // Depth of 'end's tokens (going backwards)            
  >
    struct Execute<S, Cur, commands<r, RestCommands...>, Depth, commands<FirstPrevCmd, PrevCommands...>, DepthBack> :
      std::conditional<
        DepthBack == 0,
        typename std::conditional<
          Depth == 0,
          Execute<S, Cur + 1, commands<RestCommands...>, Depth, commands<r, FirstPrevCmd, PrevCommands...>>,
          Execute<S, Cur,     commands<RestCommands...>, Depth, commands<r, FirstPrevCmd, PrevCommands...>>
        >::type,
        Execute<S, Cur, commands<FirstPrevCmd, r, RestCommands...>, 0, commands<PrevCommands...>, DepthBack>
      >::type
    {
    };

  template<
    typename    S,            // Stack           
    int         Cur,          // Pointer 
    typename... RestCommands, // Further commands to execute           
    int         Depth,        // Depth of 'start's tokens (going forward)   
    typename    FirstPrevCmd, // Head of list of previous commands         
    typename... PrevCommands, // Rest previous commands          
    int         DepthBack     // Depth of 'end's tokens (going backwards)     
  >
    struct Execute<S, Cur, commands<l, RestCommands...>, Depth, commands<FirstPrevCmd, PrevCommands...>, DepthBack> :
      std::conditional<
        DepthBack == 0,
        typename std::conditional<
          Depth == 0,
          Execute<S, Cur - 1, commands<RestCommands...>, Depth, commands<l, FirstPrevCmd, PrevCommands...>>,
          Execute<S, Cur,     commands<RestCommands...>, Depth, commands<l, FirstPrevCmd, PrevCommands...>>
        >::type,
        Execute<S, Cur, commands<FirstPrevCmd, l, RestCommands...>, 0, commands<PrevCommands...>, DepthBack>
      >::type
    {
    };    

  template<
    typename    S,            // Stack            
    int         Cur,          // Pointer   
    typename... RestCommands, // Further commands to execute             
    int         Depth,        // Depth of 'start's tokens (going forward)     
    typename    FirstPrevCmd, // Head of list of previous commands           
    typename... PrevCommands, // Rest previous commands            
    int         DepthBack     // Depth of 'end's tokens (going backwards)      
  >
    struct Execute<S, Cur, commands<incr, RestCommands...>, Depth, commands<FirstPrevCmd, PrevCommands...>, DepthBack> :
      std::conditional<
        DepthBack == 0,
        typename std::conditional<
          Depth == 0,
          Execute<typename add<S, Cur, 1>::result, Cur, commands<RestCommands...>, Depth, commands<incr, FirstPrevCmd, PrevCommands...>>,
          Execute<S,                               Cur, commands<RestCommands...>, Depth, commands<incr, FirstPrevCmd, PrevCommands...>>
        >::type,
        Execute<S, Cur, commands<FirstPrevCmd, incr, RestCommands...>, 0, commands<PrevCommands...>, DepthBack>
      >::type
    {
    };
 
  template<
    typename    S,            // Stack                          
    int         Cur,          // Pointer    
    typename... RestCommands, // Further commands to execute               
    int         Depth,        // Depth of 'start's tokens (going forward)      
    typename    FirstPrevCmd, // Head of list of previous commands            
    typename... PrevCommands, // Rest previous commands              
    int         DepthBack     // Depth of 'end's tokens (going backwards)        
  >
    struct Execute<S, Cur, commands<decr, RestCommands...>, Depth, commands<FirstPrevCmd, PrevCommands...>, DepthBack> :
      std::conditional<
        DepthBack == 0,
        typename std::conditional<
          Depth == 0,
          Execute<typename add<S, Cur, -1>::result, Cur, commands<RestCommands...>, Depth, commands<decr, FirstPrevCmd, PrevCommands...>>,
          Execute<S,                                Cur, commands<RestCommands...>, Depth, commands<decr, FirstPrevCmd, PrevCommands...>>
        >::type,
      Execute<S, Cur, commands<FirstPrevCmd, decr, RestCommands...>, 0, commands<PrevCommands...>, DepthBack>
      >::type
    {
    };

  template<                   
    typename    S,            // Stack
    int         Cur,          // Pointer
    typename... RestCommands, // Further commands to execute 
    int         Depth,        // Depth of 'start's tokens (going forward)
    typename    FirstPrevCmd, // Head of list of previous commands
    typename... PrevCommands, // Rest previous commands
    int         DepthBack     // Depth of 'end's tokens (going backwards)
  >
    struct Execute<S, Cur, commands<start, RestCommands...>, Depth, commands<FirstPrevCmd, PrevCommands...>, DepthBack> :
      std::conditional< // CHECK IF DEPTH_BACK IS 0 OR NOT
        // condition
        DepthBack == 0,

        typename std::conditional<
          Depth == 0, // CHECK IF DEPTH IS 0
          typename std::conditional<
            get<S, Cur>::value == 0,
            Execute<
              S, Cur, 
              commands<RestCommands...>, 1,
              commands<start, FirstPrevCmd, PrevCommands...>, 0
            >,
            Execute<
              S, Cur, 
              commands<RestCommands...>, 0,
              commands<start, FirstPrevCmd, PrevCommands...>, 0
            >
          >::type,

          Execute<
            S, Cur, 
            commands<RestCommands...>, Depth + 1,
            commands<start, FirstPrevCmd, PrevCommands...>, 0
          >
        >::type,

        // otherwise (is depth back is not 0, than just go further left)
        typename std::conditional< // check if it is last 'start' needed to start loop again
          DepthBack == 1,
          Execute<
            S, Cur,
            commands<RestCommands...>, 0,
            commands<start, FirstPrevCmd, PrevCommands...>, 0
          >,
          Execute<
            S, Cur, 
            commands<FirstPrevCmd, start, RestCommands...>, 0, 
            commands<PrevCommands...>, DepthBack - 1>
        >::type
      >::type
    {
    };

  template<
    typename    S,            // Stack
    int         Cur,          // Pointer
    typename... RestCommands, // Further commands to execute 
    int         Depth,        // Depth of 'start's tokens (going forward)
    typename    FirstPrevCmd, // Head of list of previous commands
    typename... PrevCommands, // Rest previous commands
    int         DepthBack     // Depth of 'end's tokens (going backwards)
  >
    struct Execute<S, Cur, commands<end, RestCommands...>, Depth, commands<FirstPrevCmd, PrevCommands...>, DepthBack> :
      // upd start
      std::conditional< // CHECK IF DEPTH IS 0
        Depth == 0,
        typename std::conditional< // CHECK DEPTH_BACK IS 0
          DepthBack == 0, 
          typename std::conditional< // CHECK IF DEPTH_BACK IS NOT 0
            get<S, Cur>::value != 0,
            Execute< // case when depth was 0 and we are going back to the loop
              S, Cur, 
              commands<FirstPrevCmd, end, RestCommands...>, 0, 
              commands<PrevCommands...>, 1
            >,
            Execute< // case when depth was 0, but S[Cur] was 0, so we are just going further 
              S, Cur, 
              commands<RestCommands...>, 0, 
              commands<end, FirstPrevCmd, PrevCommands...>, 0
            >
          >::type,
          Execute< // otherwise go backwards with incremented DepthBack waiting now for one more 'start' tokens to loop
            S, Cur, 
            commands<FirstPrevCmd, end, RestCommands...>, 0,
            commands<PrevCommands...>, DepthBack + 1
          >
        >::type,
        Execute<S, Cur, commands<RestCommands...>, Depth - 1, commands<end, FirstPrevCmd, PrevCommands...>, DepthBack>
      >::type
      // upd end
      // prev: Execute<S, Cur, commands<RestCommands...>, (Depth > 0 ? Depth - 1 : 0)>
    {
    };

  template<typename S, int Cur, int Depth, typename... PrevCommands, int DepthBack>
    struct Execute<S, Cur, commands<>, Depth, commands<PrevCommands...>, DepthBack>
    {
      using result = S;
      static constexpr int cur   = Cur;
      static constexpr int depth = Depth;
    };

  // ***************
  // *** EXAMPLE ***
  // ***************

  using result_stack =
    Execute<
      stack<0, 0, 0, 0, 0>, 0,
      char_commands<
        '+', '+', '+',
        '[',
             '>', '+', '+',
             '[',
                  '>', '+', '<',
                  '-',
             ']',
             '<',
             '-',
        ']', 
        '>', '>', '>', '+'
      >::result
    >::result;

} /* end of 'tp5::bf' namespace */

/* END OF 'tp5-bf.h' FILE */
